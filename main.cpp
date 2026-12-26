#include <cerrno>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <csignal>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <string>
#include <sys/wait.h>
#include <unistd.h>
#include <sys/resource.h>
#include <vector>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <seccomp.h>

using namespace std;
using namespace std::filesystem;

volatile sig_atomic_t g_xephyr_pid = -1;
string g_auth_path;

bool isWayland() {
  //Here I used getenv() to look if the linux is wayland or not

  if (getenv("WAYLAND_DISPLAY") != nullptr &&
      getenv("WAYLAND_DISPLAY")[0] != '\0') {
    return true;
  } else {
    return false;
  }
}

string WaylandSocket(){
  const char *runtime_dir = getenv("XDG_RUNTIME_DIR");
  const char *wayland_disp = getenv("WAYLAND_DISPLAY");
  if (runtime_dir != nullptr && wayland_disp != nullptr && runtime_dir[0] != '\0' && wayland_disp[0] != '\0'){
    string way_sock = string(runtime_dir) + "/" + string(wayland_disp);
    const string prefix = string(runtime_dir) + "/";
    if (way_sock.rfind(prefix, 0) != 0) return ""; 
    if (exists(way_sock) && is_socket(way_sock)){
      return way_sock;
    }
    else{
      return "";
    }
  }
  else{
    return "";
  }
}


bool isX11(){
  const char *X11 = getenv("DISPLAY");
  if (X11 != nullptr && !string(X11).empty()){
    return true;
  }
  else{
    return false;
  }
}

bool isPDF(const int &fd) {
  int PdfRate = 0;
  struct stat st;
  int rc = fstat(fd, &st);
  if (rc != 0) return false;
  if (!S_ISREG(st.st_mode)){
    cerr<<"Please enter a real path"<<endl;
    return false;
  }
  string magicbyt(4096, '\0');
  size_t reading = min(size_t(st.st_size), size_t(4096));
  if(st.st_size < 312) return false;
  else{
    pread(fd, magicbyt.data(), reading, 0); 
    for (int i = 0; i < 16; ++i){
      if(magicbyt[i] == '%' && magicbyt[i+1] == 'P' && magicbyt[i+2] == 'D' && magicbyt[i+3] == 'F' && magicbyt[i+4] == '-'
       && magicbyt[i+6] == '.'){
        PdfRate++;
        break;
      }
    }
      if (PdfRate != 1){
        return false;
      }

      for (int i = 0; i < reading-6; ++i){
        if (magicbyt[i] == ' ' && magicbyt[i+1] == '0' && magicbyt[i+2] == ' '
          && magicbyt[i+3] == 'o' && magicbyt[i+4] == 'b' && magicbyt[i+5] == 'j'){
          PdfRate++;
          break;
        }
      }
      if (PdfRate != 2){
        return false;
      }

      string tailbyt(128, '\0');
      pread(fd, tailbyt.data(), 128, st.st_size-128);
      for (int i = 0; i < 123; ++i){
        if(tailbyt[i] == '%' && tailbyt[i+1] == '%' && tailbyt[i+2] == 'E' && tailbyt[i+3] == 'O'
          && tailbyt[i+4] == 'F'){
          PdfRate++;
          break;
        }
      }
      if (PdfRate != 3){
        return false;
      }
  }
  if (PdfRate == 3) return true;
  else return false;
}


int TOCTUA(const string &path){
  int fd = open(path.c_str(), O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);
  return fd;
}

void catchsignal(int sig){
  if (g_xephyr_pid > 0){
    kill(g_xephyr_pid, SIGTERM);
  }
  if (!g_auth_path.empty()){
    unlink(g_auth_path.c_str());
  }
   _exit(128 + sig);
}

string createXephyrauth(){
  char xeuphyr_auth_path[] = "/tmp/Xephyr_auth_XXXXXX";
  int auth_fd = mkstemp(xeuphyr_auth_path);
  if(auth_fd < 0) return "";

  int urand_fd = open("/dev/urandom", O_RDONLY);
            unsigned char tmp[16];
            if (urand_fd < 0) {
              close(auth_fd);
              unlink(xeuphyr_auth_path);
              return "";
          }
            ssize_t r = read(urand_fd, tmp, 16);
            unsigned char title[44] = {
              0xFF, 0xFF, 0x00, 0x00, 0x00,
              0x00, 0x00, 0x12, 'M', 'I', 'T',
              '-', 'M', 'A', 'G', 'I', 'C', '-',
              'C', 'O', 'O', 'K', 'I', 'E','-', '1',
              0x00, 0x10
              };
            if (r != 16){
              close(urand_fd);
              unlink(xeuphyr_auth_path);
              return "";
            }
            for (int i = 0; i < 16; ++i){
              title[28 + i] = tmp[i];
            }
            for(unsigned int written = 0; written < 44;){
              ssize_t w = write(auth_fd, title + written, 44 - written);
              if (w <= 0){
                close(auth_fd);
                unlink(xeuphyr_auth_path);
                return "";
              }
              written += w;
            }
  close(urand_fd);
  close(auth_fd);
  return string(xeuphyr_auth_path);
}

bool limit(){
    class rlimit ramusagelimits{
    ramusagelimits.rlim_cur = 3ULL * 1024 * 1024 * 1024,
    ramusagelimits.rlim_max = 3ULL * 1024 * 1024 * 1024
    };
    class rlimit forklimit{
        forklimit.rlim_cur = 2048,
        forklimit.rlim_max = 2048     
    };
    class rlimit cpulimit{
        cpulimit.rlim_cur = 900,
        cpulimit.rlim_max = 1200
    };
    class rlimit coredumplimit{
      coredumplimit.rlim_cur = 0,
      coredumplimit.rlim_max = 0
    };  
    class rlimit fdlimit{
      fdlimit.rlim_cur = 1024,
      fdlimit.rlim_max = 2048
    };

    int fdlmt = setrlimit(RLIMIT_NOFILE, &fdlimit);
    int coredumplmt = setrlimit(RLIMIT_CORE, &coredumplimit);
    int cpulmt = setrlimit(RLIMIT_CPU, &cpulimit);
    int ramusagelmt = setrlimit(RLIMIT_AS, &ramusagelimits);
    int forklmt = setrlimit(RLIMIT_NPROC, &forklimit);
    if (fdlmt == 0 && coredumplmt == 0 && cpulmt == 0 && ramusagelmt == 0 && forklmt == 0){
      return true;
    }
    else{
      return false;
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
    cout << R"(
   _______  _______  _______  __   __  ______    _______     _______  ______   _______
  |       ||       ||       ||  | |  ||    _ |  |       |   |       ||      | |       |
  |  _____||    ___||       ||  | |  ||   | ||  |    ___|   |    _  ||  _    ||    ___|
  | |_____ |   |___ |       ||  |_|  ||   |_||_ |   |___    |   |_| || | |   ||   |___
  |_____  ||    ___||      _||       ||    __  ||    ___|   |    ___|| |_|   ||    ___|
   _____| ||   |___ |      |_|       ||   |  | ||   |___    |   |    |       ||   |
  |_______||_______||_______||_______||___|  |_||_______|   |___|    |______| |___|
  
  )";
    path pdf_path(argv[1]);
    int fd = TOCTUA(pdf_path.string());
    if (fd < 0){
      cerr<<"TOCTUA error:File may contain malware"<<endl;
      return 1;
    }

    if (isPDF(fd) && fd >= 0) {
      string uid_str = to_string(getuid());
      string gid_str = to_string(getgid());
      string auth_path = createXephyrauth();
      if (auth_path.empty()) return 1;
      g_auth_path = auth_path;
       pid_t xephyr_pid = -1;
       string xephyr_disp, xephyr_sock;
    if (!isWayland() && !isX11()){
      cerr<<"Cannot find either of wayland or X11"<<endl;
      unlink(auth_path.c_str());
      close(fd);
      return 1;
    }
    if(!isWayland() && isX11()){
      for (int i = 99; i < 199; ++i){
                string pathcont = "/tmp/.X11-unix/X" + to_string(i);
                if(!exists(pathcont)){
                  xephyr_disp = ":" + to_string(i);
                  xephyr_sock = pathcont;
                  break;
                }         
            }
            if (xephyr_disp.empty()){
              cerr<<"Cannot find available X socket"<<endl;
              unlink(auth_path.c_str());
              close(fd);
              return 1;
            }
          xephyr_pid = fork();
          g_xephyr_pid = xephyr_pid;
          if(g_xephyr_pid > 0){
            signal(SIGINT, catchsignal);
            signal(SIGTERM, catchsignal);
          }
      if (xephyr_pid < 0){
        cerr<<"xephyr fork error"<<endl;
        unlink(auth_path.c_str());
        close(fd);
        return 1;
      }
    }
    if (xephyr_pid == 0){
      close(fd);
      execlp("Xephyr", "Xephyr", xephyr_disp.c_str(), "-auth", 
        auth_path.c_str(), "-screen", "1280x800", "-no-host-grab", 
         "-nolisten", "tcp", nullptr
        );
      perror("Xephyr error");
      _exit(1);
    }
    if (xephyr_pid > 0){
      for (int i = 0; i < 51; ++i){
            usleep(20000);
        if (exists(xephyr_sock)){
          break;
        }
      }
      if(!exists(xephyr_sock)){
        cerr<<"xephyr:X socket cannot found"<<endl;
        int status;
        kill(xephyr_pid, SIGTERM);
        waitpid(xephyr_pid, &status, 0);
        unlink(auth_path.c_str());
        close(fd);
        return 1;
      }
      
    }
     
      int pid = fork();
      if (pid == 0) {
        string fd_str = to_string(fd);
        int seccomp_fd = memfd_create("seccomp", MFD_ALLOW_SEALING);
        if (seccomp_fd < 0){
          cerr<<"memfd create failed"<<endl;
          close(fd);
          _exit(1);
        }
        scmp_filter_ctx ctx = seccomp_init(SCMP_ACT_ALLOW);
        if (ctx == nullptr){
          close(fd);
          close(seccomp_fd);
          _exit(1);
        }
        seccomp_rule_add(ctx, SCMP_ACT_ERRNO(EACCES), SCMP_SYS(mount), 0);
        seccomp_rule_add(ctx, SCMP_ACT_ERRNO(EACCES), SCMP_SYS(ptrace), 0);
        seccomp_rule_add(ctx, SCMP_ACT_ERRNO(EACCES), SCMP_SYS(umount2), 0);
        seccomp_rule_add(ctx, SCMP_ACT_ERRNO(EACCES), SCMP_SYS(unshare), 0);
        seccomp_rule_add(ctx, SCMP_ACT_ERRNO(EACCES), SCMP_SYS(bpf), 0);
        seccomp_rule_add(ctx, SCMP_ACT_ERRNO(EACCES), SCMP_SYS(io_uring_setup), 0);
        seccomp_rule_add(ctx, SCMP_ACT_ERRNO(EACCES), SCMP_SYS(kexec_load), 0);
        seccomp_rule_add(ctx, SCMP_ACT_ERRNO(EACCES), SCMP_SYS(reboot), 0);
        seccomp_rule_add(ctx, SCMP_ACT_ERRNO(EACCES), SCMP_SYS(init_module), 0);
        seccomp_rule_add(ctx, SCMP_ACT_ERRNO(EACCES), SCMP_SYS(setns), 0);
        seccomp_rule_add(ctx, SCMP_ACT_ERRNO(EACCES), SCMP_SYS(keyctl), 0);
        seccomp_rule_add(ctx, SCMP_ACT_ERRNO(EACCES), SCMP_SYS(add_key), 0);
        seccomp_rule_add(ctx, SCMP_ACT_ERRNO(EACCES), SCMP_SYS(userfaultfd), 0);
        seccomp_rule_add(ctx, SCMP_ACT_ERRNO(EACCES), SCMP_SYS(open_by_handle_at), 0);
        int seccomp_export = seccomp_export_bpf(ctx, seccomp_fd);
        if (seccomp_export < 0) {
          close(fd);
          close(seccomp_fd);
          seccomp_release(ctx);
          _exit(1);
        }
        lseek(seccomp_fd, 0, SEEK_SET);
        seccomp_release(ctx);
        string seccompfd_str = to_string(seccomp_fd);
        vector<const char*> arguments = {
                "bwrap", "--ro-bind", "/usr", "/usr", "--ro-bind",
                 "/lib", "/lib", "--ro-bind", "/bin", "/bin", "--ro-bind",
                 "/etc/fonts", "/etc/fonts", "--ro-bind", "/etc/ld.so.cache", "/etc/ld.so.cache", 
                 "--ro-bind-try", "/lib64", "/lib64", "--uid", uid_str.c_str(), "--gid", gid_str.c_str(),
                 "--proc", "/proc", "--tmpfs", "/tmp", "--seccomp", seccompfd_str.c_str(),
                 "--dev", "/dev", "--ro-bind-data", fd_str.c_str(), "/tmp/document.pdf",
                 "--unshare-all", "--dir", "/run",
                 "--new-session", "--cap-drop", "ALL", "--die-with-parent",
                 "--hostname", "sandbox", "--clearenv", "--setenv", "HOME", "/tmp",
                 "--setenv", "PATH", "/usr/bin:/bin",
        };
          if (!limit()){
            close(fd);
            _exit(1);
          }
            
        if (isWayland()) {
          string wayland_socket = WaylandSocket();
          if(!wayland_socket.empty()){
            const char *WAYLAND_DISPLAY = getenv("WAYLAND_DISPLAY");
            const char *XDG_RUNTIME_DIR = getenv("XDG_RUNTIME_DIR");
            if (WAYLAND_DISPLAY == nullptr || WAYLAND_DISPLAY[0] == '\0'){
              cerr<<"WAYLAND_DISPLAY is missing or empty"<<endl;
              close(fd);
              _exit(1);
            }
            if (XDG_RUNTIME_DIR == nullptr || XDG_RUNTIME_DIR[0] == '\0'){
              cerr<<"XDG_RUNTIME_DIR is missing or empty"<<endl;
              close(fd);
              _exit(1);
            }
             arguments.push_back("--ro-bind");
             arguments.push_back(wayland_socket.c_str());
             arguments.push_back(wayland_socket.c_str());
             arguments.push_back("--setenv");
             arguments.push_back("WAYLAND_DISPLAY");
             arguments.push_back(WAYLAND_DISPLAY);
             arguments.push_back("--setenv");
             arguments.push_back("XDG_RUNTIME_DIR");
             arguments.push_back(XDG_RUNTIME_DIR);
             arguments.push_back("/usr/bin/zathura");
             arguments.push_back("/tmp/document.pdf");
             arguments.push_back(nullptr);
            execvp(arguments[0], const_cast<char* const*>(arguments.data()));
            perror("Cannot open bubblewrap");
            close(fd);
            _exit(1);
           }
          else{
            cerr<<"Wayland Socket Error"<<endl;
            close(fd);
            _exit(1);
          }
        } else {
          if (isX11()){
             arguments.push_back("--ro-bind");
             arguments.push_back(xephyr_sock.c_str());
             arguments.push_back(xephyr_sock.c_str());
             arguments.push_back("--ro-bind");
             arguments.push_back(auth_path.c_str());
             arguments.push_back(auth_path.c_str());
             arguments.push_back("--setenv");
             arguments.push_back("XAUTHORITY");
             arguments.push_back(auth_path.c_str());
             arguments.push_back("--setenv");
             arguments.push_back("DISPLAY");
             arguments.push_back(xephyr_disp.c_str());
             arguments.push_back("/usr/bin/zathura");
             arguments.push_back("/tmp/document.pdf");
             arguments.push_back(nullptr);
            execvp(arguments[0], const_cast<char* const*>(arguments.data()));
          perror("Cannot open bubblewrap");
          close(fd);
          _exit(1);
        }
        else{
          cerr<<"X11 error"<<endl;
          _exit(1);
        }
       }
      }
      if (pid < 0) {
        perror("fork error");
        if (xephyr_pid > 0){
          int status;
          kill(xephyr_pid, SIGTERM);
          waitpid(xephyr_pid, &status, 0);
        }
        unlink(auth_path.c_str());
        close(fd);
        return 1;
      }

      if (pid > 0) {
        int status;
        waitpid(pid, &status, 0);
        unlink(auth_path.c_str());
        if(xephyr_pid > 0){
          kill(xephyr_pid, SIGTERM);
          waitpid(xephyr_pid, nullptr, 0);
        }
        close(fd);
        int exitnum = WIFEXITED(status);
        if (exitnum != 0){
          return WEXITSTATUS(status);
        }
        if (WIFSIGNALED(status)){
          cerr<<strsignal(WTERMSIG(status))<<endl;
          return 1;
        }
      }

    } else {
      cout << "File is not a pdf" << endl;
      close(fd);
      return 1;
    }
  }
  return 0;
}
//Im going to work on it especially for wayland so It is not a completed project    
