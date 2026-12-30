#ifndef WALLPAPERMANAGER_H
#define WALLPAPERMANAGER_H

#include <map>
#include <string>
#include <vector>

#include "base/settings.h"
#include "base/signal.h"
#include "base/thread_pool.h"

/**
 * One of the shipped wallpaper designs, in both of its halves.
 *
 * The 1.4 concept set ships each design twice, drawn from one SVG with two tone tables, so the
 * pair is one wallpaper rather than two. `id` is the name the session remembers; `light` and
 * `dark` are the files that show it in each tone.
 */
struct WallpaperConcept
{
    std::string id;
    std::string title;
    std::string note;
    std::string light;
    std::string dark;
};

/**
 * The desktop background: the wallpaper in use, the wallpapers the user
 * brought in, and the folders they added as libraries. ThemeManager owns the
 * D-Bus interface and hands this part of it over here.
 *
 * Every wallpaper the user picks is copied into the session's own data
 * directory, so moving or deleting the original leaves the desktop alone.
 *
 * A shipped concept is the one exception, because it is not one file: it is a design with a
 * light half and a dark half. Picking either half records the design, and when the desktop
 * changes tone the other half is put up. The user chose "Night Bloom", not "the file whose
 * name happens to end in -dark.png", and a wallpaper that turned into a colour or a photograph
 * on its own would be the desktop disagreeing with a decision nobody made.
 */
class WallpaperManager
{
public:
    // dataDirectories, when given, is where the desktop's own wallpapers are looked for instead of
    // the machine's data directories. Nothing in the session passes one; a test points it at a
    // fixture root, since a unit test has no business reading or writing /usr/share.
    explicit WallpaperManager(cutefish::base::Settings &settings,
                              const std::vector<std::string> &dataDirectories = {});
    ~WallpaperManager();

    WallpaperManager(const WallpaperManager &) = delete;
    WallpaperManager &operator=(const WallpaperManager &) = delete;

    std::string wallpaper() const;
    void setWallpaper(const std::string &path);

    // The design the current wallpaper is a half of, or empty when it is a photograph,
    // a folder's image or a file the user brought in.
    std::string wallpaperConcept() const;
    void setWallpaperConcept(const std::string &id);
    // The shipped designs, in the order their catalogue lists them.
    std::vector<WallpaperConcept> wallpaperConcepts() const;

    // The tone the desktop is in. Only a concept reacts: its other half goes up.
    void setDarkMode(bool darkMode);

    std::vector<std::string> userWallpapers() const;
    void removeUserWallpaper(const std::string &path);

    std::vector<std::string> wallpaperFolders() const;
    void addWallpaperFolder(const std::string &path);
    void removeWallpaperFolder(const std::string &path);
    std::vector<std::string> wallpaperFolderImages(const std::string &path);

    int backgroundType() const;
    void setBackgroundType(int type);

    std::string backgroundColor() const;
    void setBackgroundColor(const std::string &color);

    cutefish::base::Signal<std::string> wallpaperChanged;
    cutefish::base::Signal<std::string> wallpaperConceptChanged;
    cutefish::base::Signal<> userWallpapersChanged;
    cutefish::base::Signal<> wallpaperFoldersChanged;
    cutefish::base::Signal<std::string> wallpaperFolderImagesChanged;
    cutefish::base::Signal<> backgroundTypeChanged;
    cutefish::base::Signal<> backgroundColorChanged;

private:
    template<typename T>
    void write(const std::string &key, const T &value);
    void syncWallpaperFolder(const std::string &folder);
    void onWallpaperFolderSynced(const std::string &folder, bool copied);

    bool isSystemWallpaper(const std::string &path) const;
    std::string importUserWallpaper(const std::string &path) const;
    void loadConcepts();
    const WallpaperConcept *findConcept(const std::string &id) const;
    const WallpaperConcept *conceptOfFile(const std::string &path) const;
    // Puts up the half of the chosen design that the current tone calls for.
    void applyConcept();

    cutefish::base::Settings &m_settings;
    // <data directory>/backgrounds/cutefishos, for each directory the service was built with.
    std::vector<std::string> m_wallpaperDirectories;

    std::string m_wallpaperPath;
    std::vector<WallpaperConcept> m_concepts;
    std::string m_wallpaperConcept;
    bool m_darkMode = false;
    std::vector<std::string> m_userWallpapers;
    std::vector<std::string> m_wallpaperFolders;
    // The copies being made, by folder.
    std::map<std::string, cutefish::base::Job> m_syncingFolders;

    int m_backgroundType = 0;
    std::string m_backgroundColor;
};

#endif // WALLPAPERMANAGER_H
