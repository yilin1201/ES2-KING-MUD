/*---
description: Filesystem access simul_efuns.
author: Annihilator <taedlar@gmail.com>
---*/

void assure_file (string file);   // log_file 會用到，先宣告

void cat (string file) {
    seteuid (getuid (previous_object ()));
    write (read_file(file));
}

void log_file (string file, string text) {
    // 寫到 /log/ 底下的子資料夾（例如 channel/CHANNELS）時，
    // 資料夾不存在就先建立（2026-12-05）。
    if (strsrch (file, "/") >= 0)
        assure_file (LOG_DIR + file);
    seteuid (getuid (previous_object ()));
    write_file (LOG_DIR + file, text);
}

void assure_file (string file) {
    string path, dir, *dirs;

    seteuid (getuid (previous_object ()));
    if (file_size (file) != -1)
        return; // already exists

    dirs = explode (file, "/");
    path = "";
    seteuid (ROOT_UID);
    foreach (dir in dirs[0..<2]) {
        if (dir == "")
            continue;
        path += "/" + dir;
        switch (file_size (path)) {
        case -1:
            mkdir (path);
            break;
        case -2:
            continue;
        default:
            return;
        }
    }
}

string base_name (object ob) {
    string file;

    if (sscanf (file_name(ob), "%s#%*d", file) == 2)
        return file;
    else
        return file_name (ob);
}
