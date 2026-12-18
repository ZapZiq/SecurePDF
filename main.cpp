#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <sys/wait.h>
#include <unistd.h>
using namespace std;
using namespace std::filesystem;

bool isWayland() {
  //Here I used getenv() to look if the linux is wayland or not

  if (getenv("WAYLAND_DISPLAY") != nullptr &&
      getenv("WAYLAND_DISPLAY")[0] != '\0') {
    return true;
  } else {
    return false;
  }
}

bool isPDF(const string &path) {
  // Check %PDF- magic bytes

  char ffb[5] = {};
  ifstream file(path, ios::binary);
  if (!file.is_open()) {
    cerr << "Cannot open the file" << endl;
    return false;
  } else {
    file.read(ffb, 5);
    if (file.gcount() != 5)
      return false;
    if (ffb[0] == '%' && ffb[1] == 'P' && ffb[2] == 'D' && ffb[3] == 'F' &&
        ffb[4] == '-') {
      return true;
    } else {
      return false;
    }
  }
}

int main(int argc, char *argv[]) {
  if (argc < 2) {
    cerr << "Missing arguments" << endl;
    return 1;
  }
  if (argc > 2) {
    cerr << "too many arguments" << endl;
    return 1;
  }
  if (argc == 2) {
    std::cout << R"(
   _______  _______  _______  __   __  ______    _______     _______  ______   _______
  |       ||       ||       ||  | |  ||    _ |  |       |   |       ||      | |       |
  |  _____||    ___||       ||  | |  ||   | ||  |    ___|   |    _  ||  _    ||    ___|
  | |_____ |   |___ |       ||  |_|  ||   |_||_ |   |___    |   |_| || | |   ||   |___
  |_____  ||    ___||      _||       ||    __  ||    ___|   |    ___|| |_|   ||    ___|
   _____| ||   |___ |      |_|       ||   |  | ||   |___    |   |    |       ||   |
  |_______||_______||_______||_______||___|  |_||_______|   |___|    |______| |___|
  
  )";
    path pdf_path(argv[1]);

    if (!is_regular_file(pdf_path)) {
      cout << "Please enter a existing file" << endl;
      return 1;
    }
    if (isPDF(pdf_path.string()) == true) {
      int pid = fork();
      if (pid == 0) {
        string pdf = canonical(pdf_path).string();
        const char *xauth = getenv("XAUTHORITY");
        string xauth_path =
            xauth ? xauth : (string(getenv("HOME")) + "/.Xauthority");
            // Sandbox zathura and bind only the target PDF read-only
            
        if (isWayland()) {
          const char *runtime_dir = getenv("XDG_RUNTIME_DIR");
          const char *wayland_disp = getenv("WAYLAND_DISPLAY");
          string wayland_sock = string(runtime_dir) + "/" + wayland_disp;

          execlp("bwrap", "bwrap", "--ro-bind", "/usr", "/usr", "--ro-bind",
                 "/lib", "/lib", "--ro-bind", "/bin", "/bin", "--ro-bind",
                 "/etc", "/etc", "--ro-bind", "/lib64", "/lib64", "--ro-bind",
                 wayland_sock.c_str(), wayland_sock.c_str(), "--proc", "/proc",
                 "--dev", "/dev", "--ro-bind", pdf.c_str(), pdf.c_str(),
                 "--unshare-pid", "--unshare-net", "--unshare-ipc",
                 "--unshare-cgroup",

                 "/usr/bin/zathura", pdf.c_str(), nullptr);
          perror("Cannot open");
          return 1;
        } else {
          execlp("bwrap", "bwrap", "--ro-bind", "/usr", "/usr", "--ro-bind",
                 "/lib", "/lib", "--ro-bind", "/bin", "/bin", "--ro-bind",
                 "/etc", "/etc", "--ro-bind", "/lib64", "/lib64", "--ro-bind",
                 xauth_path.c_str(), xauth_path.c_str(), "--proc", "/proc",
                 "--dev", "/dev", "--ro-bind", "/tmp/.X11-unix",
                 "/tmp/.X11-unix", "--ro-bind", pdf.c_str(), pdf.c_str(),
                 "--unshare-pid", "--unshare-net", "--unshare-ipc",
                 "--unshare-cgroup",

                 "/usr/bin/zathura", pdf.c_str(), nullptr);
          perror("Cannot open");
          return 1;
        }
      }
      if (pid > 0) {
        int status;
        waitpid(pid, &status, 0);
      }
      if (pid < 0) {
        perror("Cannot copy check the free space");
        return 1;
      }

    } else {
      cout << "File is not a pdf" << endl;
      return 1;
    }
  }
  return 0;
}
