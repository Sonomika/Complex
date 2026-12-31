// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The preset folder: Documents/Sonomika/Complex, one ".complex" file per preset; the packs are folders in it (Packs.h).
// The file's name is the preset's name, so files can be renamed, copied and shared like any others. Also the one-time
// move out of the old single file.
#pragma once
#include "Files.h"
#include <algorithm>
#include <cctype>
#include <cstring>
#ifdef _WIN32
#include <direct.h>
#include <io.h>
extern "C" __declspec(dllimport) long __stdcall SHGetFolderPathW(void*, int, void*, unsigned long, wchar_t*);
#else
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

static const char* const kPresetExt = ".complex";

#ifdef _WIN32
inline std::string narrowUtf8(const wchar_t* w)
{
    std::string out;
    for (; *w; ++w) {
        uint32_t c = (uint16_t)*w;
        if (c >= 0xD800 && c < 0xDC00 && w[1]) c = 0x10000 + ((c - 0xD800) << 10) + ((uint16_t) * ++w - 0xDC00);
        if (c < 0x80)
            out += (char)c;
        else if (c < 0x800) {
            out += (char)(0xC0 | c >> 6);
            out += (char)(0x80 | (c & 0x3F));
        } else if (c < 0x10000) {
            out += (char)(0xE0 | c >> 12);
            out += (char)(0x80 | (c >> 6 & 0x3F));
            out += (char)(0x80 | (c & 0x3F));
        } else {
            out += (char)(0xF0 | c >> 18);
            out += (char)(0x80 | (c >> 12 & 0x3F));
            out += (char)(0x80 | (c >> 6 & 0x3F));
            out += (char)(0x80 | (c & 0x3F));
        }
    }
    return out;
}
#endif

// where the system keeps documents (wherever the user has moved them to) and settings
inline std::string systemFolder(bool documents)
{
#ifdef _WIN32
    wchar_t w[1024] = {};
    if (SHGetFolderPathW(nullptr, documents ? 5 : 26, nullptr, 0, w) == 0 && w[0]) return narrowUtf8(w);
    const char* const base = std::getenv(documents ? "USERPROFILE" : "APPDATA");
    return std::string(base ? base : ".") + (documents ? "/Documents" : "");
#else
    const char* const home = std::getenv("HOME");
    const std::string h = home ? home : ".";
#ifdef __APPLE__
    return h + (documents ? "/Documents" : "/Library/Application Support");
#else
    return h + (documents ? "/Documents" : "/.config");
#endif
#endif
}

inline void makeFolders(const std::string& path)
{
    for (size_t i = 1; i <= path.size(); ++i)
        if (i == path.size() || path[i] == '/') {
            const std::string p = path.substr(0, i);
#ifdef _WIN32
            _wmkdir(widenUtf8(p).c_str());
#else
            mkdir(p.c_str(), 0755);
#endif
        }
}

inline bool fileExists(const std::string& path)
{
    FILE* f = openUtf8(path, "rb");
    if (f) std::fclose(f);
    return f != nullptr;
}

inline bool deleteFile(const std::string& path)
{
#ifdef _WIN32
    const std::wstring w = widenUtf8(path);
    if (_wremove(w.c_str()) == 0) return true;
    _wchmod(w.c_str(), 0600); // it may be marked read-only
    return _wremove(w.c_str()) == 0;
#else
    return std::remove(path.c_str()) == 0;
#endif
}

inline bool renameFile(const std::string& from, const std::string& to)
{
#ifdef _WIN32
    return _wrename(widenUtf8(from).c_str(), widenUtf8(to).c_str()) == 0;
#else
    return std::rename(from.c_str(), to.c_str()) == 0;
#endif
}

inline void deleteEmptyFolder(const std::string& path)
{
#ifdef _WIN32
    _wrmdir(widenUtf8(path).c_str());
#else
    rmdir(path.c_str());
#endif
}

inline std::string lowerCase(std::string s)
{
    for (char& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

// the folders in a folder, in no order
inline std::vector<std::string> listFolders(const std::string& dir)
{
    std::vector<std::string> out;
#ifdef _WIN32
    _wfinddata_t d;
    const intptr_t h = _wfindfirst(widenUtf8(dir + "/*").c_str(), &d);
    if (h != -1) {
        do {
            if ((d.attrib & _A_SUBDIR) && d.name[0] != L'.') out.push_back(narrowUtf8(d.name));
        } while (_wfindnext(h, &d) == 0);
        _findclose(h);
    }
#else
    if (DIR* h = opendir(dir.c_str())) {
        while (const dirent* d = readdir(h)) {
            struct stat s;
            if (d->d_name[0] != '.' && stat((dir + "/" + d->d_name).c_str(), &s) == 0 && S_ISDIR(s.st_mode))
                out.push_back(d->d_name);
        }
        closedir(h);
    }
#endif
    return out;
}

// the presets in a folder: file names without the ending, in alphabetical order
inline std::vector<std::string> listPresetFiles(const std::string& dir)
{
    std::vector<std::string> out;
    const size_t e = std::strlen(kPresetExt);
    const auto add = [&](const std::string& n) {
        if (n.size() > e && n[0] != '.' && lowerCase(n.substr(n.size() - e)) == kPresetExt)
            out.push_back(n.substr(0, n.size() - e));
    };
#ifdef _WIN32
    _wfinddata_t d;
    const intptr_t h = _wfindfirst(widenUtf8(dir + "/*").c_str(), &d);
    if (h != -1) {
        do {
            if (!(d.attrib & _A_SUBDIR)) add(narrowUtf8(d.name));
        } while (_wfindnext(h, &d) == 0);
        _findclose(h);
    }
#else
    if (DIR* h = opendir(dir.c_str())) {
        while (const dirent* d = readdir(h)) add(d->d_name);
        closedir(h);
    }
#endif
    std::sort(out.begin(), out.end(), [](const std::string& a, const std::string& b) {
        const std::string la = lowerCase(a), lb = lowerCase(b);
        return la != lb ? la < lb : a < b;
    });
    return out;
}

// a preset's name without what would break the file or look odd: "|", line ends, spaces around it
inline std::string tidyName(std::string n)
{
    for (char& c : n)
        if ((unsigned char)c < 32 || c == '|') c = ' ';
    while (!n.empty() && n.back() == ' ') n.pop_back();
    while (!n.empty() && n[0] == ' ') n.erase(0, 1);
    return n.empty() ? "Untitled" : n;
}

// the file name for a preset's name: Windows doesn't allow every sign
inline std::string fileNameFor(const std::string& name)
{
    std::string f = tidyName(name);
    for (char& c : f)
        if (std::strchr("<>:\"/\\?*", c)) c = '-';
    if (f[0] == '.') f[0] = '-';
    if (f.back() == '.') f.back() = '-';
    static const char* const taken[] = {"con", "prn", "aux", "nul"};
    const std::string l = lowerCase(f), stem = l.substr(0, l.find('.'));
    bool device = stem.size() == 4 && (stem.compare(0, 3, "com") == 0 || stem.compare(0, 3, "lpt") == 0) &&
                  stem[3] >= '0' && stem[3] <= '9';
    for (const char* t : taken) device = device || stem == t;
    return device ? "_" + f : f;
}

// gives a preset a name and a file no other one has ("Bloom", then "Bloom 2"); self may keep its own
inline void setUniqueName(UserPreset& up, const std::string& name, const std::vector<UserPreset>& list,
                          const std::string& dir, const UserPreset* self = nullptr)
{
    const std::string base = tidyName(name);
    std::string n = base, f;
    for (int k = 2;; ++k) {
        f = fileNameFor(n);
        const std::string lf = lowerCase(f);
        bool taken = false;
        for (const UserPreset& o : list) taken = taken || (&o != self && lowerCase(o.file) == lf);
        const bool own = self && lowerCase(self->file) == lf;
        if (!taken && (own || !fileExists(dir + "/" + f + kPresetExt))) break;
        n = base + " " + std::to_string(k);
    }
    up.name = n;
    up.file = f;
}

inline std::string presetPath(const std::string& dir, const UserPreset& up)
{
    return dir + "/" + up.file + kPresetExt;
}

inline bool readUserPreset(const std::string& dir, const std::string& file, UserPreset& up)
{
    std::vector<UserPreset> in;
    if (!readPresetFile(dir + "/" + file + kPresetExt, in) || in.empty()) return false;
    up = in[0];
    up.file = file;
    if (fileNameFor(up.name) != file) up.name = file; // renamed outside the synth
    return true;
}

// Moves what older versions kept in one hidden folder. The old preset file goes only once every preset in it has been
// written to a file of its own and read back the same; if anything fails the new files go and the old one stays.
inline bool moveOldPresets(const std::string& oldFile, const std::string& dir)
{
    std::vector<UserPreset> old, done;
    if (!readPresetFile(oldFile, old)) return true; // nothing to move
    makeFolders(dir);
    bool ok = true;
    for (UserPreset& up : old) {
        setUniqueName(up, up.name, done, dir);
        ok = writePresetFile(presetPath(dir, up), {up});
        done.push_back(up);
        UserPreset back;
        ok = ok && readUserPreset(dir, up.file, back) && back.name == up.name && back.vals == up.vals;
        if (!ok) break;
    }
    const std::vector<std::string> seen = listPresetFiles(dir);
    for (const UserPreset& up : done) ok = ok && std::find(seen.begin(), seen.end(), up.file) != seen.end();
    // (an old file that can't go would be moved again every time)
    if (ok && deleteFile(oldFile)) return true;
    for (const UserPreset& up : done) deleteFile(presetPath(dir, up));
    return false;
}

inline void moveSettingFile(const std::string& oldDir, const std::string& newDir, const char* name)
{
    if (!fileExists(oldDir + "/" + name)) return;
    makeFolders(newDir);
    if (!fileExists(newDir + "/" + name)) renameFile(oldDir + "/" + name, newDir + "/" + name);
}
