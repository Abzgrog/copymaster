#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include "options.h"
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdbool.h>

#define MAX_SAFE_SIZE_STACK 100000

void FatalError(char c, const char* msg, int exit_status);
void PrintCopymasterOptions(struct CopymasterOptions* cpm_options);
void validate_options(const struct CopymasterOptions* cpm_options);
void copy_file_lseek(int fd_in, int fd_out, struct CopymasterOptions* cpm_options);
blkcnt_t get_block_size(const char* infile);
off_t get_max_buffer_size();
int open_input_file(const char* infile);
int open_output_file(const struct CopymasterOptions* cpm_options);
void process_file_copy(const struct CopymasterOptions* cpm_options);
void apply_umask_options(struct CopymasterOptions* cpm_options);
void perform_copy(int fd_in, int fd_out, size_t buffer_size, size_t bytes_to_copy);

int main(int argc, char* argv[]) {
    struct CopymasterOptions cpm_options = ParseCopymasterOptions(argc, argv);
    validate_options(&cpm_options);
    
    if (cpm_options.umask) {
        apply_umask_options(&cpm_options);
    }
    
    process_file_copy(&cpm_options);
    return 0;
}

void FatalError(char c, const char* msg, int exit_status) {
    fprintf(stderr, "%c:%d:%s:%s\n", c, errno, strerror(errno), msg);
    exit(exit_status);
}

int open_input_file(const char* infile) {
    return open(infile, O_RDONLY);
}

int open_output_file(const struct CopymasterOptions* cpm_options) {
    int flags = O_WRONLY;
    mode_t mode = 0666;
    /* prepinac -c 0777 --create 0777 */
    if (cpm_options->create) {
        flags |= O_CREAT | O_EXCL;
        mode = cpm_options->create_mode;
    /* prepinac -a --append */
    } else if (cpm_options->append) {
        flags |= O_APPEND;
    /* prepinac -o --overwrite */
    } else if (cpm_options->overwrite) {
        flags |= O_TRUNC;
    } else {
        flags |= O_CREAT | O_TRUNC;
    }

    return open(cpm_options->outfile, flags, mode);
}

void perform_copy(int fd_in, int fd_out, size_t buffer_size, size_t bytes_to_copy) {
    char* buffer = malloc(buffer_size);
    if (!buffer) {
        FatalError('B', "INA CHYBA", 21);
    }

    ssize_t bytes_read;
    ssize_t total_bytes_copied = 0;

    size_t read_amount = buffer_size;
    if (bytes_to_copy > 0) {
        read_amount = (bytes_to_copy < buffer_size) ? bytes_to_copy : buffer_size;
    }

    while ((bytes_read = read(fd_in, buffer, read_amount)) > 0) {
        ssize_t bytes_written_total = 0;
        while (bytes_written_total < bytes_read) {
            ssize_t bytes_written = write(fd_out, buffer + bytes_written_total, bytes_read - bytes_written_total);
            if (bytes_written == -1) {
                free(buffer);
                close(fd_in);
                close(fd_out);
                FatalError('B', "INA CHYBA", 21);
            }
            bytes_written_total += bytes_written;
        }
        
        total_bytes_copied += bytes_read;
        
        if (bytes_to_copy > 0) {
            if (total_bytes_copied >= bytes_to_copy) {
                break;
            }
            size_t remaining = bytes_to_copy - total_bytes_copied;
            read_amount = (remaining < buffer_size) ? remaining : buffer_size;
        }
    }

    free(buffer);

    if (bytes_read == -1) {
        close(fd_in);
        close(fd_out);
        FatalError('B', "INA CHYBA", 21);
    }
}
/* prepinac -l x,pos1,pos2,num --lseek x,pos1,pos2,num */
void copy_file_lseek(int fd_in, int fd_out, struct CopymasterOptions* cpm_options) {
    int whence_in = (cpm_options->lseek_options.pos1 >= 0) ? SEEK_SET : SEEK_END;
    off_t offset_in = (cpm_options->lseek_options.pos1 >= 0) ? cpm_options->lseek_options.pos1 : -cpm_options->lseek_options.pos1;
    
    int whence_out;
    off_t offset_out = (cpm_options->lseek_options.pos2 >= 0) ? cpm_options->lseek_options.pos2 : -cpm_options->lseek_options.pos2;

    switch (cpm_options->lseek_options.x) {
        case 'b': whence_out = SEEK_SET; break;
        case 'e': whence_out = SEEK_END; break;
        case 'c': whence_out = SEEK_CUR; break;
        default:
            FatalError('l', "INA CHYBA", 33);
            return;
    }

    if (lseek(fd_in, offset_in, whence_in) == -1) {
        FatalError('l', "CHYBA POZICIE infile", 33);
    }
    if (lseek(fd_out, offset_out, whence_out) == -1) {
        FatalError('l', "CHYBA POZICIE outfile", 33);
    }
    /* prepinac -f --fast a prepinac -s --slow */
    size_t buffer_size;
    if (cpm_options->fast) {
        buffer_size = get_max_buffer_size();
    } else if (cpm_options->slow) {
        buffer_size = 1;
    } else {
        buffer_size = get_block_size(cpm_options->infile);
    }

    perform_copy(fd_in, fd_out, buffer_size, cpm_options->lseek_options.num);
}

void process_file_copy(const struct CopymasterOptions* cpm_options) {
    if (cpm_options->inode) {
        struct stat st;
        if (stat(cpm_options->infile, &st) == -1) {
            FatalError('i', "INA CHYBA", 27);
        }
        if (!S_ISREG(st.st_mode)) {
            FatalError('i', "ZLY TYP VSTUPNEHO SUBORU", 27);
        }
        if (st.st_ino != cpm_options->inode_number) {
            FatalError('i', "ZLY INODE", 27);
        }
    }

    if (cpm_options->link) {
        if (link(cpm_options->infile, cpm_options->outfile) == -1) {
            if (errno == ENOENT) FatalError('K', "VSTUPNY SUBOR NEEXISTUJE", 30);
            if (errno == EEXIST) FatalError('K', "VYSTUPNY SUBOR UZ EXISTUJE", 30);
            FatalError('K', "INA CHYBA", 30);
        }
        return; 
    }

    int fd_input = open_input_file(cpm_options->infile);
    if (fd_input == -1) {
        if (cpm_options->append) FatalError('a', "SUBOR NEEXISTUJE", 22);
        if (cpm_options->overwrite) FatalError('o', "SUBOR NEEXISTUJE", 24);
        FatalError('B', "SUBOR NEEXISTUJE", 21);
    }

    int fd_output = open_output_file(cpm_options);
    if (fd_output == -1) {
        close(fd_input);
        if (cpm_options->create) {
            if (errno == EEXIST) FatalError('c', "SUBOR EXISTUJE", 23);
            if (errno == EACCES) FatalError('c', "ZLE PRAVA", 23);
            FatalError('c', "INA CHYBA", 23);
        }
        if (cpm_options->append) {
             if (errno == ENOENT) FatalError('a', "SUBOR NEEXISTUJE", 22);
             FatalError('a', "INA CHYBA", 22);
        }
        if (cpm_options->overwrite) {
            if (errno == ENOENT) FatalError('o', "SUBOR NEEXISTUJE", 24);
            FatalError('o', "INA CHYBA", 24);
        }
        FatalError('B', "INA CHYBA", 21);
    }

    if (cpm_options->lseek) {
        copy_file_lseek(fd_input, fd_output, (struct CopymasterOptions*)cpm_options);
    } else {
        size_t buffer_size;
        if (cpm_options->fast) {
            buffer_size = get_max_buffer_size();
        } else if (cpm_options->slow) {
            buffer_size = 1;
        } else {
            buffer_size = get_block_size(cpm_options->infile);
        }
        perform_copy(fd_input, fd_output, buffer_size, 0);
    }

    if (close(fd_input) != 0) {
        close(fd_output);
        FatalError('B', "INA CHYBA", 21);
    }
    if (close(fd_output) != 0) {
        FatalError('B', "INA CHYBA", 21);
    }

    if (cpm_options->truncate) {
        if (cpm_options->truncate_size < 0) {
            FatalError('t', "ZAPORNA VELKOST", 31);
        }
        
        struct stat st;
        if (stat(cpm_options->infile, &st) == -1) {
            FatalError('t', "INA CHYBA", 31);
        }
        //prepinac -t --truncate
        if (S_ISREG(st.st_mode)) {
            if (truncate(cpm_options->infile, cpm_options->truncate_size) == -1) {
                FatalError('t', "INA CHYBA", 31);
            }
        }
    }
    //prepinac --chmode
    if (cpm_options->chmod) {
        if (chmod(cpm_options->outfile, cpm_options->chmod_mode) == -1) {
            FatalError('m', "INA CHYBA", 34);
        }
    }
    if (cpm_options->delete_opt) {
        struct stat st;
        if (stat(cpm_options->infile, &st) == -1) {
            FatalError('d', "INA CHYBA", 26);
        }
        if (S_ISREG(st.st_mode)) {
            if (unlink(cpm_options->infile) == -1) {
                if (errno == EACCES || errno == EPERM) {
                    FatalError('d', "SUBOR NEBOL ZMAZANY", 26);
                }
                FatalError('d', "INA CHYBA", 26);
            }
        }
    }
}

void validate_options(const struct CopymasterOptions* cpm_options) {
    if (cpm_options->fast && cpm_options->slow) {
        fprintf(stderr, "KONFLIKT PREPINACOV\n");
        exit(42);
    }
    if (cpm_options->append && cpm_options->overwrite) {
        fprintf(stderr, "KONFLIKT PREPINACOV\n");
        exit(42);
    }
    if (cpm_options->create && cpm_options->overwrite) {
        fprintf(stderr, "KONFLIKT PREPINACOV\n");
        exit(42);
    }
    if (cpm_options->create && cpm_options->append) {
        fprintf(stderr, "KONFLIKT PREPINACOV\n");
        exit(42);
    }
    if (cpm_options->link && (cpm_options->create || cpm_options->overwrite || cpm_options->append)) {
        fprintf(stderr, "KONFLIKT PREPINACOV\n");
        exit(42);
    }
    if (cpm_options->sparse && (cpm_options->create || cpm_options->overwrite || cpm_options->append || cpm_options->link)) {
        fprintf(stderr, "KONFLIKT PREPINACOV\n");
        exit(42);
    }
    
    if (cpm_options->umask) {
        int i = 0;
        while (i < 9 && cpm_options->umask_options[i][0] != '\0') {
            const char* option = cpm_options->umask_options[i];
            
            if (strlen(option) != 3) {
                FatalError('u', "ZLA MASKA", 32);
            }
            
            char user_type = option[0];
            char operation = option[1];
            char permission = option[2];
            
            if (user_type != 'u' && user_type != 'g' && user_type != 'o') {
                FatalError('u', "ZLA MASKA", 32);
            }
            
            if (operation != '+' && operation != '-') {
                FatalError('u', "ZLA MASKA", 32);
            }
            
            if (permission != 'r' && permission != 'w' && permission != 'x') {
                FatalError('u', "ZLA MASKA", 32);
            }
            
            i++;
        }
        
        if (i == 0) {
            FatalError('u', "ZLA MASKA", 32);
        }
    }
}

blkcnt_t get_block_size(const char* infile) {
    struct stat st;
    if (stat(infile, &st) == 0) {
        return (st.st_blksize > 0 && st.st_blksize <= MAX_SAFE_SIZE_STACK) ? st.st_blksize : MAX_SAFE_SIZE_STACK;
    }
    return 8192; 
}

off_t get_max_buffer_size() {
    return 16 * 1024 * 1024;
}

void PrintCopymasterOptions(struct CopymasterOptions* cpm_options) {
    if (cpm_options == NULL) return;
    printf("infile:        %s\n", cpm_options->infile);
    printf("outfile:       %s\n", cpm_options->outfile);
    printf("fast:          %d\n", cpm_options->fast);
    printf("slow:          %d\n", cpm_options->slow);
    printf("create:        %d\n", cpm_options->create);
    printf("create_mode:   %o\n", (unsigned int)cpm_options->create_mode);
    printf("overwrite:     %d\n", cpm_options->overwrite);
    printf("append:        %d\n", cpm_options->append);
    printf("lseek:         %d\n", cpm_options->lseek);
    printf("lseek_options.x:    %c\n", cpm_options->lseek_options.x);
    printf("lseek_options.pos1: %ld\n", cpm_options->lseek_options.pos1);
    printf("lseek_options.pos2: %ld\n", cpm_options->lseek_options.pos2);
    printf("lseek_options.num:  %lu\n", cpm_options->lseek_options.num);
}
/* prepinac -u UTR,UTR,... --umask UTR,UTR,... */
void apply_umask_options(struct CopymasterOptions* cpm_options) {
    mode_t current_umask = umask(0);
    umask(current_umask); 
    
    mode_t new_umask = current_umask;
    int i = 0;
    
    while (i < 9 && cpm_options->umask_options[i][0] != '\0') {
        const char* option = cpm_options->umask_options[i];
        
        if (strlen(option) != 3) {
            FatalError('u', "ZLA MASKA", 32);
        }
        
        char user_type = option[0];  // u, g, o
        char operation = option[1];  // +, -
        char permission = option[2]; // r, w, x
        
        mode_t permission_bit = 0;
        switch (permission) {
            case 'r': permission_bit = S_IRUSR; break;
            case 'w': permission_bit = S_IWUSR; break;
            case 'x': permission_bit = S_IXUSR; break;
            default:
                FatalError('u', "ZLA MASKA", 32);
        }
        
        if (user_type == 'g') {
            permission_bit >>= 3; 
        } else if (user_type == 'o') {
            permission_bit >>= 6; 
        }
        
        if (operation == '+') {
            new_umask &= ~permission_bit;
        } else if (operation == '-') {
            new_umask |= permission_bit; }
            else {
            FatalError('u', "ZLA MASKA", 32);
        }
        
        i++;
    }
    
    umask(new_umask);
}