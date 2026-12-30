#include "serial.h"
#include "ramfs.h"
#include "ata.h"
static int text_equal(const char *left, const char *right) {
    while (*left && *right && *left == *right) { ++left; ++right; }
    return *left == '\0' && *right == '\0';
}


#define FILE_COUNT 128
#define FILE_NAME 128
#define FILE_DATA 4096
typedef struct { char name[FILE_NAME]; char data[FILE_DATA]; int directory; } entry_t;
static entry_t files[FILE_COUNT], staging[FILE_COUNT];

static unsigned text_length(const char *s) {
    unsigned n = 0; while (s[n]) ++n; return n;
}
static void text_copy(char *dst, const char *src) {
    while ((*dst++ = *src++)) {}
}
static int file_find(const char *name) {
    for (int i = 0; i < FILE_COUNT; ++i)
        if (files[i].name[0] && text_equal(files[i].name, name)) return i;
    return -1;
}
static char cwd[FILE_NAME] = "/";
static int resolve_path(const char *arg, char *out) {
    unsigned n = 0;
    if (*arg != '/') {
        text_copy(out, cwd); n = text_length(out);
        if (n > 1) { if (n + 1 >= FILE_NAME) return 0; out[n++] = '/'; }
    }
    while (*arg) {
        if (n + 1 >= FILE_NAME || *arg <= ' ') return 0;
        out[n++] = *arg++;
    }
    while (n > 1 && out[n-1] == '/') --n;
    out[n] = 0;
    for (unsigned i = 0; i < n; ++i) {
        if (out[i] == '/' && (out[i+1] == '/' ||
            (out[i+1] == '.' && (out[i+2] == '/' || !out[i+2] ||
             (out[i+2] == '.' && (out[i+3] == '/' || !out[i+3])))))) return 0;
    }
    return n > 0;
}
static int is_dir(const char *path) {
    int i = file_find(path);
    return text_equal(path, "/") || (i >= 0 && files[i].directory);
}
static int parent_exists(const char *path) {
    char parent[FILE_NAME]; text_copy(parent, path);
    unsigned n = text_length(parent);
    while (n > 1 && parent[n-1] != '/') --n;
    parent[n > 1 ? n-1 : 1] = 0;
    return is_dir(parent);
}
static int child_of(const char *path, const char *parent) {
    unsigned n = text_length(parent);
    for (unsigned i = 0; i < n; ++i) if (path[i] != parent[i]) return 0;
    return n == 1 ? path[1] != 0 : path[n] == '/';
}
static int file_create(const char *name) {
    unsigned n = text_length(name);
    if (n < 2 || n >= FILE_NAME || !parent_exists(name)) return -1;
    for (unsigned i = 0; i < n; ++i)
        if (name[i] <= ' ') return -1;
    int existing = file_find(name);
    if (existing >= 0) return existing;
    for (int i = 0; i < FILE_COUNT; ++i) {
        if (!files[i].name[0]) {
            text_copy(files[i].name, name);
            files[i].data[0] = 0;
            files[i].directory = 0;
            return i;
        }
    }
    return -1;
}

#define SNAP_SECTORS ((sizeof(files)+511)/512)
static uint32_t checksum(const unsigned char *p,unsigned n) {
    uint32_t h=2166136261u;
    while(n--) h=(h ^ *p++)*16777619u;
    return h;
}
static int disk_ready(void) {
    uint16_t s[256];
    if(ata_identify(s)) return 0;
    uint32_t capacity=(uint32_t)s[60]|((uint32_t)s[61]<<16);
    if(capacity != 4096 || ata_read_sector(0,s)) return 0;
    const unsigned char *p=(const unsigned char *)s;
    const char *magic="FCHICKEN-RAMFS-DISK-v1";
    while(*magic) if(*p++!=(unsigned char)*magic++) return 0;
    return 1;
}
static int snapshot(int save) {
    uint16_t s[256];
    unsigned char *bytes=(unsigned char *)(save ? files : staging);
    if(!disk_ready()) return -1;
    for(unsigned i=0;i<SNAP_SECTORS;i++){
        unsigned char *p=(unsigned char *)s;
        if(save){
            for(unsigned j=0;j<512;j++){
                unsigned k=i*512+j;
                p[j]=k<sizeof(files)?bytes[k]:0;
            }
            if(ata_write_sector(i+2,s)) return -1;
        }else{
            if(ata_read_sector(i+2,s)) return -1;
            for(unsigned j=0;j<512 && i*512+j<sizeof(files);j++) bytes[i*512+j]=p[j];
        }
    }
    uint32_t hash=checksum(bytes,sizeof(files));
    if(save){
        for(unsigned j=0;j<256;j++) s[j]=0;
        s[0]=0x4643;s[1]=1;s[2]=(uint16_t)hash;s[3]=(uint16_t)(hash>>16);
        return ata_write_sector(1,s);
    }
    if(ata_read_sector(1,s)||s[0]!=0x4643||s[1]!=1||
       hash!=((uint32_t)s[2]|((uint32_t)s[3]<<16))) return -1;
    for(unsigned i=0;i<FILE_COUNT;i++){
        if(staging[i].name[FILE_NAME-1] || staging[i].data[FILE_DATA-1] ||
           (staging[i].directory!=0 && staging[i].directory!=1)) return -1;
        if(staging[i].name[0] && staging[i].name[0]!='/') return -1;
    }
    for(unsigned i=0;i<sizeof(files);i++) ((unsigned char *)files)[i]=bytes[i];
    text_copy(cwd,"/");
    return 0;
}


static int package_command(const char *cmd,const char *arg){
    static const char *names[]={"welcome","sysinfo","manual"};
    static const char *contents[]={"Welcome to Fried Chicken!","FChicken native kernel - use uname, mem, tasks and diskinfo.","Use mkdir, cd, ls, write, cat, savefs and loadfs."};
    if(text_equal(cmd,"pkg-list")){
        for(unsigned i=0;i<3;i++){serial_write(names[i]);serial_write("\n");}
        return 1;
    }
    if(!text_equal(cmd,"pkg-install") && !text_equal(cmd,"pkg-remove") && !text_equal(cmd,"pkg-installed")) return 0;
    if(text_equal(cmd,"pkg-installed")){
        for(unsigned i=0;i<FILE_COUNT;i++) if(files[i].name[0] && child_of(files[i].name,"/packages")){
            serial_write(files[i].name);serial_write("\n");
        }
        return 1;
    }
    for(unsigned i=0;i<3;i++) if(text_equal(arg,names[i])){
        char path[FILE_NAME]="/packages/";
        text_copy(path+10,names[i]);
        int slot=file_find(path);
        if(text_equal(cmd,"pkg-remove")){
            if(slot<0 || files[slot].directory) serial_write("Package not installed\n");
            else {files[slot].name[0]=0;files[slot].data[0]=0;serial_write("Package removed\n");}
            return 1;
        }
        if(!is_dir("/packages")){
            if(file_find("/packages")>=0){serial_write("Package directory conflict\n");return 1;}
            int dir=file_create("/packages");
            if(dir<0){serial_write("Filesystem full\n");return 1;}
            files[dir].directory=1;
        }
        if(slot>=0){serial_write("Package path already exists\n");return 1;}
        slot=file_create(path);
        if(slot<0)serial_write("Filesystem full\n");
        else {text_copy(files[slot].data,contents[i]);serial_write("Package installed\n");}
        return 1;
    }
    serial_write("Unknown bundled package\n");
    return 1;
}


static int system_command(const char *cmd,const char *arg){
    if(text_equal(cmd,"sys-init")){
        static const char *dirs[]={"/etc","/home","/var","/var/log","/tmp","/bin"};
        for(unsigned i=0;i<6;i++){
            if(is_dir(dirs[i])) continue;
            if(file_find(dirs[i])>=0){serial_write("System path conflict\n");return 1;}
            int slot=file_create(dirs[i]);
            if(slot<0){serial_write("System initialization incomplete\n");return 1;}
            files[slot].directory=1;
        }
        int slot=file_find("/etc/hostname");
        if(slot<0){
            slot=file_create("/etc/hostname");
            if(slot<0){serial_write("Cannot create hostname\n");return 1;}
            text_copy(files[slot].data,"fchicken");
        }
        serial_write("System directories initialized\n");return 1;
    }
    if(text_equal(cmd,"hostname")){
        int slot=file_find("/etc/hostname");
        if(!*arg){
            serial_write(slot>=0 && !files[slot].directory ? files[slot].data : "fchicken");
            serial_write("\n");return 1;
        }
        unsigned n=text_length(arg);
        if(n>63){serial_write("Hostname too long\n");return 1;}
        for(unsigned i=0;i<n;i++){
            char c=arg[i];
            if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-')){
                serial_write("Invalid hostname\n");return 1;
            }
        }
        slot=file_create("/etc/hostname");
        if(slot<0 || files[slot].directory)serial_write("Run sys-init first or resolve path conflict\n");
        else text_copy(files[slot].data,arg);
        return 1;
    }
    if(text_equal(cmd,"whoami")){serial_write("kernel (privileged console)\n");return 1;}
    if(text_equal(cmd,"sys-status")){
        serial_write("FChicken System\n");
        serial_write(is_dir("/etc")?"Configuration directory: present\n":"Configuration directory: missing\n");
        serial_write(is_dir("/var/log")?"Log directory: present\n":"Log directory: missing\n");
        serial_write("Storage: manual savefs/loadfs\n");
        serial_write("Execution: privileged kernel shell\n");
        return 1;
    }
    return 0;
}


/* FCVM1: printable hexadecimal bytecode, eight unsigned registers. */
static int vm_hex(char c){
    if(c>='0'&&c<='9')return c-'0';
    if(c>='a'&&c<='f')return c-'a'+10;
    if(c>='A'&&c<='F')return c-'A'+10;
    return -1;
}
static int vm_run(const char *src){
    static unsigned char program[2048];
    unsigned n=0,pc=0;
    uint32_t r[8]={0};
    if(!src[0]||!src[1]||!src[2]||!src[3]||!src[4]||
       src[0]!='F'||src[1]!='C'||src[2]!='V'||src[3]!='M'||src[4]!='1')return -1;
    src+=5;
    while(*src){
        if(*src==' '||*src=='\n'||*src=='\t'){src++;continue;}
        int a=vm_hex(*src++);
        if(!*src)return -1;
        int b=vm_hex(*src++);
        if(a<0||b<0||n>=sizeof(program))return -1;
        program[n++]=(unsigned char)((a<<4)|b);
    }
    for(unsigned steps=0;steps<100000;steps++){
        if(pc>=n)return -1;
        unsigned op=program[pc++];
        if(op==0)return 0;
        if(op==1){
            if(n-pc<5)return -1;
            unsigned d=program[pc++];
            if(d>=8)return -1;
            uint32_t v=0;
            for(unsigned j=0;j<4;j++)v|=(uint32_t)program[pc++]<<(8*j);
            r[d]=v;
        }else if(op>=2&&op<=5){
            if(n-pc<2)return -1;
            unsigned d=program[pc++],s=program[pc++];
            if(d>=8||s>=8)return -1;
            if(op==2)r[d]+=r[s];
            if(op==3)r[d]-=r[s];
            if(op==4)r[d]*=r[s];
            if(op==5){if(!r[s])return -1;r[d]/=r[s];}
        }else if(op==6||op==7){
            if(pc>=n)return -1;
            unsigned d=program[pc++];
            if(d>=8)return -1;
            if(op==6)serial_write_hex(r[d]);
            else serial_write_char((char)(r[d]&127));
        }else if(op==8||op==9){
            unsigned d=0;
            if(op==9){if(pc>=n)return -1;d=program[pc++];if(d>=8)return -1;}
            if(n-pc<2)return -1;
            unsigned target=program[pc]|((unsigned)program[pc+1]<<8);pc+=2;
            if(target>=n)return -1;
            if(op==8||!r[d])pc=target;
        }else if(op==10){
            if(pc>=n)return -1;
            unsigned len=program[pc++];
            if(n-pc<len)return -1;
            while(len--)serial_write_char((char)(program[pc++]&127));
        }else return -1;
    }
    return -1;
}
static int application_command(const char *cmd,const char *arg){
    if(text_equal(cmd,"run")){
        char path[FILE_NAME];
        int i=resolve_path(arg,path)?file_find(path):-1;
        if(i<0||files[i].directory)serial_write("Application not found\n");
        else if(vm_run(files[i].data))serial_write("\nFCVM: invalid program or execution limit\n");
        else serial_write("\nFCVM: exited successfully\n");
        return 1;
    }
    if(text_equal(cmd,"vm-demo")){
        if(vm_run("FCVM1 0a 0e 48656c6c6f2046436869636b656e 00"))serial_write("VM demo failed\n");
        else serial_write("\n");
        return 1;
    }
    return 0;
}

int file_command(const char *cmd, char *arg) {
    char path[FILE_NAME];
    if (application_command(cmd,arg)) return 1;
    if (system_command(cmd,arg)) return 1;
    if (package_command(cmd,arg)) return 1;
    if (text_equal(cmd,"savefs") || text_equal(cmd,"loadfs")) {
        if(snapshot(text_equal(cmd,"savefs"))) serial_write("Snapshot failed: dedicated FChicken disk required or invalid snapshot\n");
        else serial_write("Snapshot complete\n");
    } else if (text_equal(cmd, "pwd")) {
        serial_write(cwd); serial_write("\n");
    } else if (text_equal(cmd, "cd")) {
        if (text_equal(arg, "..")) {
            unsigned n = text_length(cwd);
            while (n > 1 && cwd[n-1] != '/') --n;
            cwd[n > 1 ? n-1 : 1] = 0;
        } else if (resolve_path(*arg ? arg : "/", path) && is_dir(path)) text_copy(cwd, path);
        else serial_write("Directory not found\n");
    } else if (text_equal(cmd, "ls")) {
        if (!resolve_path(*arg ? arg : cwd, path) || !is_dir(path)) {
            serial_write("Directory not found\n"); return 1;
        }
        for (int i = 0; i < FILE_COUNT; ++i) {
            if (!files[i].name[0] || !child_of(files[i].name, path)) continue;
            const char *name = files[i].name + text_length(path) + (text_equal(path, "/") ? 0 : 1);
            const char *p = name; while (*p && *p != '/') ++p;
            if (*p) continue;
            serial_write(name); if (files[i].directory) serial_write("/");
            serial_write("\n");
        }
    } else if (text_equal(cmd, "touch") || text_equal(cmd, "mkdir")) {
        int i = resolve_path(arg, path) ? file_find(path) : -1;
        int dir = text_equal(cmd, "mkdir");
        if (!resolve_path(arg, path) || (i >= 0 && files[i].directory != dir))
            serial_write("Invalid path or conflicting type\n");
        else if ((i = file_create(path)) < 0) serial_write("Cannot create entry\n");
        else files[i].directory = dir;
    } else if (text_equal(cmd, "cat") || text_equal(cmd, "rm") || text_equal(cmd, "rmdir")) {
        int i = resolve_path(arg, path) ? file_find(path) : -1;
        if (i < 0) serial_write("Entry not found\n");
        else if (text_equal(cmd, "rmdir")) {
            if (!files[i].directory || text_equal(path, cwd) || child_of(cwd, path)) {
                serial_write("Cannot remove directory\n"); return 1;
            }
            for (int j = 0; j < FILE_COUNT; ++j)
                if (files[j].name[0] && child_of(files[j].name, path)) {
                    serial_write("Directory not empty\n"); return 1;
                }
            files[i].name[0] = 0;
        } else if (files[i].directory) serial_write("Is a directory\n");
        else if (text_equal(cmd, "rm")) { files[i].name[0] = 0; files[i].data[0] = 0; }
        else { serial_write(files[i].data); serial_write("\n"); }
    } else if (text_equal(cmd, "write") || text_equal(cmd, "append")) {
        char *data = arg;
        while (*data && *data != ' ') ++data;
        if (!*data) { serial_write("Usage: write NAME TEXT / append NAME TEXT\n"); return 1; }
        *data++ = 0;
        if (!resolve_path(arg, path)) { serial_write("Invalid path\n"); return 1; }
        int i = file_find(path);
        if (i >= 0 && files[i].directory) { serial_write("Is a directory\n"); return 1; }
        unsigned offset = i >= 0 && text_equal(cmd, "append") ? text_length(files[i].data) : 0;
        if (text_length(data) >= FILE_DATA - offset) { serial_write("File too large\n"); return 1; }
        i = file_create(path);
        if (i < 0) serial_write("Cannot create file\n");
        else text_copy(files[i].data + offset, data);
    } else if (text_equal(cmd, "df")) {
        unsigned used = 0;
        for (int i = 0; i < FILE_COUNT; ++i) if (files[i].name[0]) ++used;
        serial_write("RAM files used (hex): "); serial_write_hex(used);
        serial_write(" / 0x80\n");
    } else return 0;
    return 1;
}

