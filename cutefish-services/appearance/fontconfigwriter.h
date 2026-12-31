#ifndef FONTCONFIGWRITER_H
#define FONTCONFIGWRITER_H

#include <set>
#include <string>
#include <vector>

struct FontConfig
{
    std::string family;
    std::string fixedFamily;
    bool antialias = true;
    std::string hintStyle = "hintfull";
    std::string rgba = "rgb";
    // Last resort for Han, kana and hangul the families above lack.
    std::string cjkFamily = "Noto Sans CJK SC";
};

// Writes ~/.config/fontconfig/conf.d/99-cutefish.conf, falling back to installed families.
void writeFontConfig(const FontConfig &config);

// Every family name fontconfig knows, localized names included. Asked once per process: the
// list comes from a full scan of the font database, and the answer only changes when someone
// installs a font, which is a reason to restart the session rather than to re-scan per call.
const std::set<std::string> &knownFontFamilies();

// The first Chinese, Japanese or Korean language decides the forms of Han text
// that carries no language of its own.
std::string cjkFontForLanguages(const std::vector<std::string> &languages);

#endif
