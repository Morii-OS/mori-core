// SPDX-FileCopyrightText: 2026 Reion Wong <reionwong@gmail.com>
// SPDX-License-Identifier: BSD-3-Clause

// What the brightness manager does with a panel, tested against a panel that is not there.
//
// The Control Center's slider is the visible half of this; the half behind it is the reason the
// slider is allowed to exist at all. A machine with no backlight must not be offered a dead
// control, a level asked for must reach the panel through logind rather than be remembered only
// in memory, a level somebody else wrote must be the level reported, and a write logind refuses
// must not leave the interface claiming a brightness the panel never got.
//
// None of that can be checked on a machine with no panel, which is every machine this test runs
// on, so the sysfs tree is handed in: a directory holding a DRM connector with a status and a
// backlight whose device link points back at it, which is the shape the real one has. logind is a
// fake on the same bus, as in the power tests, and records the writes it is asked for.

#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <future>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <unistd.h>
#include <vector>

#include "base/dbus.h"
#include "base/event_loop.h"
#include "brightness/brightnessmanager.h"
#include "support/wait.h"

using namespace cutefish::base;
using namespace std::chrono_literals;
namespace fs = std::filesystem;

static const char logindService[] = "org.freedesktop.login1";
static const char logindSessionPath[] = "/org/freedesktop/login1/session/auto";
static const char logindSessionInterface[] = "org.freedesktop.login1.Session";

// The name the services daemon owns and the interface the panel's slider addresses.
static const char servicesService[] = "org.cutefish.Services";
static const char brightnessPath[] = "/org/cutefish/Services/Brightness";
static const char brightnessInterface[] = "org.cutefish.Services.Brightness";

namespace {

std::atomic<int> treeSerial {0};

// A sysfs tree with one connected panel in it.
class BacklightTree
{
public:
    explicit BacklightTree(bool withBacklight = true)
        : m_root(fs::temp_directory_path() / ("mori-brightness-" + std::to_string(::getpid())
                                              + "-" + std::to_string(++treeSerial)))
    {
        fs::create_directories(m_root / "drm" / "card0");
        addConnector("card0-eDP-1");
        if (withBacklight)
            addBacklight("card0-eDP-1", "mori_bl0", 1000, 500);
    }

    ~BacklightTree()
    {
        std::error_code ignored;
        fs::remove_all(m_root, ignored);
    }

    BacklightTree(const BacklightTree &) = delete;
    BacklightTree &operator=(const BacklightTree &) = delete;

    BrightnessManager::Roots roots() const
    {
        return BrightnessManager::Roots {(m_root / "backlight").string(), (m_root / "drm").string()};
    }

    // The value the panel holds, as written by whoever else is writing it - a hotkey, logind
    // itself, another desktop's slider.
    void setPanelValue(int raw) { write("backlight/mori_bl0/brightness", std::to_string(raw)); }

    int panelValue() const
    {
        std::ifstream file(m_root / "backlight" / "mori_bl0" / "brightness");
        int raw = -1;
        file >> raw;
        return raw;
    }

    void setStatus(const std::string &connector, const std::string &status)
    {
        write("drm/" + connector + "/status", status);
    }

    // The directory the panel's value is written through, handed to the logind fake so that a
    // write it accepts lands in the tree the manager then reads back.
    std::string backlightDir() const { return (m_root / "backlight").string(); }

    void removeBacklights() { fs::remove_all(m_root / "backlight"); }

    // A second connector with a panel of its own, at a different scale.
    void addDisplay(const std::string &connector, const std::string &backlight, int maximum, int value)
    {
        addConnector(connector);
        addBacklight(connector, backlight, maximum, value);
    }

    // A backlight with no connector link at all, which is what a firmware or platform interface
    // looks like: it drives the machine's own panel, whichever connector that turns out to be.
    void addBacklightWithoutLink(const std::string &backlight, int maximum, int value)
    {
        addBacklight("", backlight, maximum, value, false);
    }

private:
    void addConnector(const std::string &connector)
    {
        fs::create_directories(m_root / "drm" / connector);
        write("drm/" + connector + "/status", "connected");
    }

    void addBacklight(const std::string &connector, const std::string &backlight, int maximum,
                      int value, bool withLink = true)
    {
        fs::create_directories(m_root / "backlight" / backlight);
        write("backlight/" + backlight + "/max_brightness", std::to_string(maximum));
        write("backlight/" + backlight + "/brightness", std::to_string(value));
        write("backlight/" + backlight + "/type", "platform");
        if (!withLink)
            return;
        // The link a real backlight carries to the connector it belongs to, relative in the way
        // sysfs writes it - two levels up out of backlight/<name>, because a link is read from the
        // directory it sits in - and resolved by the manager rather than parsed from a name.
        std::error_code ignored;
        fs::create_directory_symlink("../../drm/" + connector,
                                     m_root / "backlight" / backlight / "device", ignored);
    }

    void write(const std::string &relative, const std::string &text)
    {
        std::ofstream file(m_root / relative);
        file << text << '\n';
    }

    fs::path m_root;
};

struct Write {
    std::string type;
    std::string device;
    uint32_t raw = 0;
};

struct Log {
    std::vector<Write> writes;
    bool enabledSeen = false;
    bool enabled = false;
    bool brightnessSeen = false;
    int brightness = -1;
};

class Recorder
{
public:
    Log log() const
    {
        std::lock_guard locker(m_mutex);
        return m_log;
    }

    template<typename F>
    void update(F &&change)
    {
        std::lock_guard locker(m_mutex);
        change(m_log);
    }

private:
    mutable std::mutex m_mutex;
    Log m_log;
};

// logind, on a connection and a thread of its own, recording the writes it is asked for. The
// panel's value is not written here: the manager asks logind to write it, which is how a slider
// reaches a panel without the desktop owning the panel's file.
//
// This thread is also the panel. It asks the published interface what it reports and moves it, the
// way the Control Center does, from a connection that is not the one the manager owns.
class Services
{
public:
    Services()
    {
        std::promise<void> ready;
        m_thread = std::thread([this, &ready] {
            EventLoop loop;
            m_loop = &loop;
            m_bus = dbus::Connection::open(dbus::Connection::Bus::Session, &loop);
            publish();
            ready.set_value();
            loop.run();
            m_objects.clear();
            m_bus.reset();
        });
        ready.get_future().wait();
    }

    ~Services()
    {
        run([this] {
            m_loop->quit();
        });
        m_thread.join();
    }

    Services(const Services &) = delete;
    Services &operator=(const Services &) = delete;

    Log log() const { return m_recorder.log(); }
    std::vector<Write> writes() const { return m_recorder.log().writes; }

    // Writes that logind turns down - an inhibited session, a device it does not know.
    void refuseWrites(bool refuse) { m_refuse = refuse; }

    // What logind does with an accepted value: it writes the panel's own file. A fake that only
    // recorded the call would leave the panel holding its old value, and the manager - which
    // reads the panel back rather than trusting its own request - would then be right to report
    // the old value, and the test would be measuring the fake instead of the code.
    void writesBacklightsTo(const std::string &directory) { m_backlightRoot = directory; }

    void askPublished()
    {
        run([this] {
            dbus::Proxy proxy(m_bus.get(), servicesService, brightnessPath, brightnessInterface);
            keep(proxy.getPropertyAsync("brightnessEnabled", [this](const dbus::Reply &reply) {
                const std::optional<dbus::Variant> value = reply.value<dbus::Variant>();
                const bool enabled = value && value->get<bool>().value_or(false);
                m_recorder.update([enabled](Log &log) {
                    log.enabled = enabled;
                    log.enabledSeen = true;
                });
            }));
            keep(proxy.getPropertyAsync("brightness", [this](const dbus::Reply &reply) {
                const std::optional<dbus::Variant> value = reply.value<dbus::Variant>();
                const int brightness = value ? int(value->get<int32_t>().value_or(-1)) : -1;
                const bool answered = !reply.isError();
                m_recorder.update([brightness, answered](Log &log) {
                    log.brightness = brightness;
                    log.brightnessSeen = answered;
                });
            }));
        });
    }

    void callSetValue(int value)
    {
        run([this, value] {
            dbus::Proxy proxy(m_bus.get(), servicesService, brightnessPath, brightnessInterface);
            keep(proxy.callAsync("setValue", [](const dbus::Reply &) {}, int32_t(value)));
        });
    }

private:
    template<typename F>
    void run(F &&function)
    {
        std::promise<void> done;
        m_loop->post([&] {
            function();
            done.set_value();
        });
        done.get_future().wait();
    }

    // A pending call that is dropped cancels itself, so the calls made above are kept until the
    // thread ends.
    void keep(dbus::PendingCall call)
    {
        m_pending.push_back(std::make_unique<dbus::PendingCall>(std::move(call)));
    }

    void publish()
    {
        auto session = std::make_unique<dbus::Object>(m_bus.get(), logindSessionPath, logindSessionInterface);
        session->addMethod("SetBrightness", "ssu", "", [this](dbus::MethodCall &call) {
            std::string type;
            std::string device;
            uint32_t raw = 0;
            if (!call.read(type, device, raw)) {
                call.replyError("org.freedesktop.DBus.Error.InvalidArgs", "SetBrightness takes a type, a device and a value");
                return;
            }
            m_recorder.update([type, device, raw](Log &log) {
                log.writes.push_back(Write {type, device, raw});
            });
            if (!m_refuse && !m_backlightRoot.empty()) {
                std::ofstream file(m_backlightRoot + "/" + device + "/brightness");
                file << raw << '\n';
            }
            if (m_refuse) {
                call.replyError("org.freedesktop.login1.OperationInProgress", "The operation was refused");
                return;
            }
            call.reply();
        });
        session->publish();
        m_objects.push_back(std::move(session));
        m_bus->requestName(logindService);
    }

    std::thread m_thread;
    EventLoop *m_loop = nullptr;
    std::unique_ptr<dbus::Connection> m_bus;
    std::vector<std::unique_ptr<dbus::Object>> m_objects;
    std::vector<std::unique_ptr<dbus::PendingCall>> m_pending;
    Recorder m_recorder;
    std::atomic<bool> m_refuse {false};
    std::string m_backlightRoot;
};

class BrightnessTest : public testing::Test
{
protected:
    EventLoop loop;
    Services services;
    BacklightTree tree;

    BrightnessTest()
    {
        services.writesBacklightsTo(tree.backlightDir());
    }

    std::unique_ptr<BrightnessManager> start(const BrightnessManager::Roots &roots)
    {
        // The services daemon keeps one connection for both buses; a test does the same, so the
        // call to logind crosses a real bus and is answered by the fake above.
        dbus::Connection *bus = dbus::Connection::session();
        auto manager = std::make_unique<BrightnessManager>(bus, bus, roots);
        manager->publish();
        bus->requestName(servicesService);
        testsupport::wait(loop, 50ms);
        return manager;
    }

    std::unique_ptr<BrightnessManager> start() { return start(tree.roots()); }

    template<typename F>
    bool until(F &&condition, std::chrono::milliseconds timeout = 5s)
    {
        return testsupport::waitFor(loop, std::forward<F>(condition), timeout);
    }
};

TEST_F(BrightnessTest, ThePanelIsFoundWhereTheMachineKeepsItsBacklight)
{
    auto manager = start();
    EXPECT_TRUE(manager->brightnessEnabled());
    EXPECT_EQ(manager->displays(), (std::vector<std::string> {"card0-eDP-1"}));
    EXPECT_EQ(manager->brightness(), 50);
    EXPECT_EQ(manager->maxBrightness(), 1000);
}

TEST_F(BrightnessTest, ALevelAskedForReachesThePanelThroughLogind)
{
    auto manager = start();
    manager->setDisplayBrightness("card0-eDP-1", 30, 0ms);

    ASSERT_TRUE(until([&] { return !services.writes().empty(); }));
    const std::vector<Write> writes = services.writes();
    ASSERT_EQ(writes.size(), 1u);
    EXPECT_EQ(writes.front().type, "backlight");
    EXPECT_EQ(writes.front().device, "mori_bl0");
    EXPECT_EQ(writes.front().raw, 300u);
    EXPECT_EQ(manager->displayBrightness("card0-eDP-1"), 30);
}

TEST_F(BrightnessTest, ThePanelIsNeverTurnedCleanlyOff)
{
    auto manager = start();
    manager->setDisplayBrightness("card0-eDP-1", 0, 0ms);

    ASSERT_TRUE(until([&] { return !services.writes().empty(); }));
    // Raw 0 switches some panels off entirely, with no way back but a reboot.
    EXPECT_EQ(services.writes().front().raw, 1u);
    EXPECT_EQ(manager->displayBrightness("card0-eDP-1"), 0);
}

TEST_F(BrightnessTest, ALevelFadesToThePanelInStepsRatherThanInOneJump)
{
    auto manager = start();
    manager->setDisplayBrightness("card0-eDP-1", 100);

    ASSERT_TRUE(until([&] {
        const std::vector<Write> writes = services.writes();
        return !writes.empty() && writes.back().raw == 1000u;
    }));
    const std::vector<Write> writes = services.writes();
    EXPECT_GE(writes.size(), 3u);
    for (size_t i = 1; i < writes.size(); ++i)
        EXPECT_GE(writes[i].raw, writes[i - 1].raw);
    EXPECT_GT(writes.front().raw, 500u);
    // The last step is the value asked for, not the last step of the curve before it.
    EXPECT_EQ(writes.back().raw, 1000u);
}

TEST_F(BrightnessTest, AValueWrittenBySomebodyElseIsTheValueReported)
{
    auto manager = start();
    tree.setPanelValue(800);

    ASSERT_TRUE(until([&] { return manager->brightness() == 80; }));
    EXPECT_EQ(manager->displayBrightness("card0-eDP-1"), 80);
}

TEST_F(BrightnessTest, AWriteLogindRefusesIsNotReportedAsIfThePanelHadIt)
{
    services.refuseWrites(true);
    auto manager = start();
    manager->setDisplayBrightness("card0-eDP-1", 30, 0ms);

    ASSERT_TRUE(until([&] { return !services.writes().empty(); }));
    // The panel still holds what it held. The interface says that, rather than the 30 that was
    // asked for and never arrived.
    ASSERT_TRUE(until([&] { return manager->brightness() == 50; }));
    EXPECT_EQ(tree.panelValue(), 500);
}

TEST_F(BrightnessTest, AMachineWithoutABacklightIsOfferedNoSlider)
{
    BacklightTree bare(false);
    auto manager = start(bare.roots());
    EXPECT_FALSE(manager->brightnessEnabled());
    EXPECT_TRUE(manager->displays().empty());
    EXPECT_EQ(manager->maxBrightness(), -1);
    EXPECT_EQ(manager->displayBrightness("card0-eDP-1"), -1);

    manager->setValue(40, 0ms);
    testsupport::wait(loop, 200ms);
    EXPECT_TRUE(services.writes().empty());
}

TEST_F(BrightnessTest, ABacklightWithNoConnectorLinkDrivesTheMachinesOwnPanel)
{
    BacklightTree firmware;
    // Replace the linked backlight with one that carries no link at all.
    fs::remove_all(firmware.backlightDir() + "/mori_bl0");
    firmware.addBacklightWithoutLink("acpi_video0", 100, 25);
    auto manager = start(firmware.roots());
    EXPECT_TRUE(manager->brightnessEnabled());
    EXPECT_EQ(manager->displays(), (std::vector<std::string> {"card0-eDP-1"}));
    EXPECT_EQ(manager->brightness(), 25);

    manager->setDisplayBrightness("card0-eDP-1", 60, 0ms);
    ASSERT_TRUE(until([&] { return !services.writes().empty(); }));
    EXPECT_EQ(services.writes().front().device, "acpi_video0");
    EXPECT_EQ(services.writes().front().raw, 60u);
}

TEST_F(BrightnessTest, AConnectorThatIsNotConnectedIsNotADisplay)
{
    BacklightTree closed;
    closed.setStatus("card0-eDP-1", "disconnected");
    auto manager = start(closed.roots());
    EXPECT_FALSE(manager->brightnessEnabled());
    EXPECT_TRUE(manager->displays().empty());
}

TEST_F(BrightnessTest, TwoPanelsAreListedAndSetSeparately)
{
    tree.addDisplay("card1-HDMI-1", "mori_hdmi_bl", 65535, 16384);
    auto manager = start();
    EXPECT_EQ(manager->displays(), (std::vector<std::string> {"card0-eDP-1", "card1-HDMI-1"}));
    EXPECT_EQ(manager->displayBrightness("card1-HDMI-1"), 25);

    manager->setDisplayBrightness("card1-HDMI-1", 50, 0ms);
    ASSERT_TRUE(until([&] {
        for (const Write &write : services.writes()) {
            if (write.device == "mori_hdmi_bl")
                return true;
        }
        return false;
    }));
    for (const Write &write : services.writes()) {
        if (write.device != "mori_hdmi_bl")
            continue;
        EXPECT_EQ(write.raw, 32768u);
    }
    // The panel that was not touched still reports its own value.
    EXPECT_EQ(manager->displayBrightness("card0-eDP-1"), 50);
}

TEST_F(BrightnessTest, TheInterfaceThePanelUsesAnswersAndMoves)
{
    auto manager = start();
    services.askPublished();

    ASSERT_TRUE(until([&] {
        const Log log = services.log();
        return log.enabledSeen && log.brightnessSeen;
    }));
    EXPECT_TRUE(services.log().enabled);
    EXPECT_EQ(services.log().brightness, 50);

    services.callSetValue(20);
    ASSERT_TRUE(until([&] {
        const std::vector<Write> writes = services.writes();
        return !writes.empty() && writes.back().raw == 200u;
    }));
    EXPECT_TRUE(until([&] { return manager->brightness() == 20; }));
}

} // namespace
