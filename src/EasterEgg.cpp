#include "EasterEgg.hpp"

#include <algorithm>
#include <cstdlib>
#include <fstream>

namespace easteregg {

std::string findAsset(const std::string& name) {
    for (const char* base : {"assets/", "../assets/"}) {
        const std::string path = std::string(base) + name;
        if (std::ifstream(path).good()) return path;
    }
    return "";
}

bool playKwitang() {
    std::string video = findAsset("kwitang.mp4");
    if (video.empty()) return false;

#if defined(_WIN32)
    std::replace(video.begin(), video.end(), '/', '\\');
    const std::string cmd = "start \"\" \"" + video + "\"";
#elif defined(__APPLE__)
    const std::string cmd = "open \"" + video + "\" >/dev/null 2>&1 &";
#else
    const std::string cmd =
        "(command -v ffplay >/dev/null 2>&1 && ffplay -noborder -autoexit -x 360 -y 640 \"" + video +
        "\" || xdg-open \"" + video + "\") >/dev/null 2>&1 &";
#endif
    return std::system(cmd.c_str()) == 0;
}

} // namespace easteregg
