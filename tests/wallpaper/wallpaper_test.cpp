// SPDX-FileCopyrightText: 2026 Mori OS
// SPDX-License-Identifier: BSD-3-Clause

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "appearance/wallpapermanager.h"
#include "base/settings.h"

namespace fs = std::filesystem;
using namespace cutefish::base;

// The 1.4 wallpaper set ships each design twice, and the desktop is expected to show the half that
// matches its tone while remembering the design the person chose. Two things can go wrong there and
// both have happened in other code: the identity can be lost (the desktop switches to the other
// design, or to a colour), or the picture can stay (the tone changes and the wallpaper does not).
// These tests put a catalogue on disk and ask which file is showing after every move.
//
// The fixture is a directory passed to the service as its data directories, so nothing here reads
// or writes /usr/share or the tester's own wallpapers.
namespace {

class WallpaperFixture
{
public:
    // No catalogue at all, which is what a machine without mori-wallpapers installed looks like.
    WallpaperFixture() : WallpaperFixture(std::string {}) {}

    explicit WallpaperFixture(const std::string &catalogue)
        : m_root(fs::temp_directory_path() / ("mori-wallpaper-test-" + std::to_string(++s_counter))),
          m_data(m_root / "share")
    {
        fs::create_directories(backgrounds());
        if (!catalogue.empty())
            write(backgrounds() / "wallpapers.json", catalogue);
    }

    ~WallpaperFixture()
    {
        std::error_code error;
        fs::remove_all(m_root, error);
    }

    fs::path backgrounds() const { return m_data / "backgrounds" / "cutefishos"; }

    // A wallpaper file's content is irrelevant here - the service only asks whether it exists - so
    // the fixture writes a name rather than a picture. What matters is that it is a real file.
    WallpaperFixture &with(const std::string &name)
    {
        write(backgrounds() / name, name);
        return *this;
    }

    std::vector<std::string> dataDirectories() const { return {m_data.string()}; }

    std::string file(const std::string &name) const { return (backgrounds() / name).string(); }

private:
    static void write(const fs::path &path, const std::string &contents)
    {
        std::ofstream out(path);
        out << contents;
    }

    fs::path m_root;
    fs::path m_data;
    inline static int s_counter = 0;
};

// Two complete designs and one with a half missing, in the shape mori-wallpapers'
// metadata/wallpapers.json installs.
const char catalogue[] = R"({
 "version": 1,
 "width": 3840,
 "height": 2160,
 "concepts": [
  {"id": "night-bloom", "title": "Night Bloom", "note": "Petals at four strengths.",
   "files": {"light": "night-bloom-light.png", "dark": "night-bloom-dark.png"}},
  {"id": "quiet-centre", "title": "Quiet Centre", "note": "One petal, off-centre.",
   "files": {"light": "quiet-centre-light.png", "dark": "quiet-centre-dark.png"}},
  {"id": "half-a-pair", "title": "Half A Pair", "note": "Its dark file was never installed.",
   "files": {"light": "half-a-pair-light.png", "dark": "half-a-pair-dark.png"}},
  {"id": "outside", "title": "Outside", "note": "A name that walks out of the directory.",
   "files": {"light": "../escape-light.png", "dark": "../../etc/passwd"}}
 ]
})";

class WallpaperTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        fixture = std::make_unique<WallpaperFixture>(catalogue);
        fixture->with("night-bloom-light.png").with("night-bloom-dark.png")
                .with("quiet-centre-light.png").with("quiet-centre-dark.png")
                .with("half-a-pair-light.png").with("photo.jpg");
        settings = std::make_unique<Settings>((fixture->backgrounds().parent_path() / "test.conf").string());
    }

    void TearDown() override
    {
        settings.reset();
        fixture.reset();
    }

    std::unique_ptr<WallpaperManager> manager()
    {
        return std::make_unique<WallpaperManager>(*settings, fixture->dataDirectories());
    }

    std::unique_ptr<WallpaperFixture> fixture;
    std::unique_ptr<Settings> settings;
};

TEST_F(WallpaperTest, OffersOnlyDesignsWithBothHalves)
{
    const std::unique_ptr<WallpaperManager> wallpapers = manager();
    const std::vector<WallpaperConcept> concepts = wallpapers->wallpaperConcepts();

    // "half-a-pair" is in the catalogue and missing a file; "outside" names a path that leaves the
    // directory. Neither is offered: a design that cannot turn with the theme is not a design.
    ASSERT_EQ(concepts.size(), 2u);
    EXPECT_EQ(concepts[0].id, "night-bloom");
    EXPECT_EQ(concepts[1].id, "quiet-centre");
    EXPECT_EQ(concepts[0].title, "Night Bloom");
    EXPECT_EQ(concepts[0].light, fixture->file("night-bloom-light.png"));
    EXPECT_EQ(concepts[0].dark, fixture->file("night-bloom-dark.png"));
}

TEST_F(WallpaperTest, SelectingEitherHalfSelectsTheDesign)
{
    const std::unique_ptr<WallpaperManager> wallpapers = manager();
    // The service starts in light mode, as a session that has not answered yet reads.
    wallpapers->setDarkMode(false);

    wallpapers->setWallpaper(fixture->file("night-bloom-dark.png"));

    EXPECT_EQ(wallpapers->wallpaperConcept(), "night-bloom");
    // Not the file that was named, but the same design in the tone the desktop is in.
    EXPECT_EQ(wallpapers->wallpaper(), fixture->file("night-bloom-light.png"));
}

TEST_F(WallpaperTest, TheToneChangeKeepsTheDesign)
{
    const std::unique_ptr<WallpaperManager> wallpapers = manager();
    std::vector<std::string> shown;
    const auto subscription = wallpapers->wallpaperChanged.connect(
            [&shown](const std::string &path) { shown.push_back(path); });

    wallpapers->setWallpaperConcept("night-bloom");
    ASSERT_EQ(wallpapers->wallpaper(), fixture->file("night-bloom-light.png"));

    wallpapers->setDarkMode(true);
    EXPECT_EQ(wallpapers->wallpaperConcept(), "night-bloom");
    EXPECT_EQ(wallpapers->wallpaper(), fixture->file("night-bloom-dark.png"));

    wallpapers->setDarkMode(false);
    EXPECT_EQ(wallpapers->wallpaper(), fixture->file("night-bloom-light.png"));

    // The compositor reloads on this signal, so a tone change that moved the picture has to emit it.
    ASSERT_EQ(shown.size(), 3u);
    EXPECT_EQ(shown[0], fixture->file("night-bloom-light.png"));
    EXPECT_EQ(shown[1], fixture->file("night-bloom-dark.png"));
    EXPECT_EQ(shown[2], fixture->file("night-bloom-light.png"));
}

TEST_F(WallpaperTest, SettingTheSameToneAgainChangesNothing)
{
    const std::unique_ptr<WallpaperManager> wallpapers = manager();
    std::vector<std::string> shown;
    const auto subscription = wallpapers->wallpaperChanged.connect(
            [&shown](const std::string &path) { shown.push_back(path); });

    wallpapers->setWallpaperConcept("quiet-centre");
    const std::size_t first = shown.size();
    wallpapers->setDarkMode(false);       // already light
    wallpapers->setWallpaperConcept("quiet-centre");  // already chosen
    EXPECT_EQ(shown.size(), first);
}

TEST_F(WallpaperTest, APhotographIsNotADesign)
{
    const std::unique_ptr<WallpaperManager> wallpapers = manager();
    wallpapers->setWallpaperConcept("night-bloom");
    ASSERT_EQ(wallpapers->wallpaperConcept(), "night-bloom");

    // The twelve inherited photographs and anything the user brought in have one file each, so there
    // is no other half to move to: choosing one ends the design, and the tone change leaves it alone.
    wallpapers->setWallpaper(fixture->file("photo.jpg"));
    EXPECT_EQ(wallpapers->wallpaperConcept(), "");
    EXPECT_EQ(wallpapers->wallpaper(), fixture->file("photo.jpg"));

    wallpapers->setDarkMode(true);
    EXPECT_EQ(wallpapers->wallpaper(), fixture->file("photo.jpg"));
}

TEST_F(WallpaperTest, AnUnknownDesignIsRefused)
{
    const std::unique_ptr<WallpaperManager> wallpapers = manager();
    wallpapers->setWallpaper(fixture->file("photo.jpg"));

    wallpapers->setWallpaperConcept("no-such-design");
    EXPECT_EQ(wallpapers->wallpaperConcept(), "");
    EXPECT_EQ(wallpapers->wallpaper(), fixture->file("photo.jpg"));
}

TEST_F(WallpaperTest, TheDesignOutlivesTheService)
{
    {
        const std::unique_ptr<WallpaperManager> wallpapers = manager();
        wallpapers->setDarkMode(true);
        wallpapers->setWallpaperConcept("night-bloom");
        ASSERT_EQ(wallpapers->wallpaper(), fixture->file("night-bloom-dark.png"));
    }

    // A new session reads the same settings file. The design is what was remembered, and the tone it
    // opens in decides which half is put up - not the file name that happened to be last written.
    const std::unique_ptr<WallpaperManager> restarted = manager();
    EXPECT_EQ(restarted->wallpaperConcept(), "night-bloom");
    restarted->setDarkMode(false);
    EXPECT_EQ(restarted->wallpaper(), fixture->file("night-bloom-light.png"));
    restarted->setDarkMode(true);
    EXPECT_EQ(restarted->wallpaper(), fixture->file("night-bloom-dark.png"));
}

TEST_F(WallpaperTest, AMissingHalfLeavesThePictureAlone)
{
    const std::unique_ptr<WallpaperManager> wallpapers = manager();
    wallpapers->setWallpaperConcept("night-bloom");
    ASSERT_EQ(wallpapers->wallpaper(), fixture->file("night-bloom-light.png"));

    // One half went away - an update that renamed a file, a partial install. The desktop keeps
    // what it is showing rather than going blank, and the next tone change keeps it too.
    std::error_code error;
    ASSERT_TRUE(fs::remove(fixture->file("night-bloom-dark.png"), error));

    wallpapers->setDarkMode(true);
    EXPECT_EQ(wallpapers->wallpaper(), fixture->file("night-bloom-light.png"));
    EXPECT_EQ(wallpapers->wallpaperConcept(), "night-bloom");

    wallpapers->setDarkMode(false);
    EXPECT_EQ(wallpapers->wallpaper(), fixture->file("night-bloom-light.png"));
}

TEST_F(WallpaperTest, WithoutACatalogueThereAreNoDesigns)
{
    WallpaperFixture empty;
    empty.with("plain.png");
    Settings written((empty.backgrounds().parent_path() / "plain.conf").string());
    const std::unique_ptr<WallpaperManager> wallpapers =
            std::make_unique<WallpaperManager>(written, empty.dataDirectories());

    EXPECT_TRUE(wallpapers->wallpaperConcepts().empty());
    wallpapers->setWallpaper(empty.file("plain.png"));
    EXPECT_EQ(wallpapers->wallpaper(), empty.file("plain.png"));
    EXPECT_EQ(wallpapers->wallpaperConcept(), "");

    // An empty catalogue is also what a machine without mori-wallpapers installed looks like; the
    // stored name of a design that is no longer shipped must not be reported as the wallpaper.
    written.setValue("Appearance/WallpaperConcept", "night-bloom");
    written.sync();
    const std::unique_ptr<WallpaperManager> after =
            std::make_unique<WallpaperManager>(written, empty.dataDirectories());
    EXPECT_EQ(after->wallpaperConcept(), "");
}

} // namespace
