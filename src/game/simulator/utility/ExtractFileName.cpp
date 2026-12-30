#include "game/simulator/utility/StackString.h"

// Wii: SplitPath. The directory keeps its last slash and the extension its dot.
static inline void SplitPath(const StringBuffer &path, StringBuffer &directory, StringBuffer &name,
                             StringBuffer &extension)
{
    char back = '\\';
    char forward = '/';
    int slash = -1;
    for (int i = path.length() - 1; i >= 0; i--) {
        if (path.charAt(i) == back || path.charAt(i) == forward) {
            slash = i;
            break;
        }
    }
    int dot = path.length();
    for (int i = dot - 1; i > slash; i--) {
        if (path.charAt(i) == '.') {
            dot = i;
            break;
        }
    }
    directory.erase();
    directory.append(path, slash + 1);
    name.erase();
    name.append(path.c_str() + slash + 1, dot - slash - 1);
    extension.erase();
    extension.append(path.c_str() + dot, -1);
}

void ExtractFileName(const StringBuffer &path, StringBuffer &name)
{
    StackString<260> extension;
    StackString<260> directory;
    SplitPath(path, directory, name, extension);
    name.append(extension, -1);
}

void ExtractExtension(const StringBuffer &path, StringBuffer &name, StringBuffer &extension)
{
    StackString<260> directory;
    StackString<260> stem;
    SplitPath(path, directory, stem, extension);
    name.copy(directory);
    name.append(stem, -1);
}
