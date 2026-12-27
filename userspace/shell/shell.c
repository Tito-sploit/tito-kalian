#include "shell/shell.h"
#include "lib/string.h"
#include "ui/ui.h"
#include "fs/fs.h"
#include "os_api.h"

#define SHELL_LINE_SIZE 128
#define SHELL_HISTORY   16
#define SHELL_ARGS      8
#define SHELL_MAX_INPUT 70      /* prompt (8 columns) + 70 keeps the line inside 80 columns */
#define SHELL_PROMPT_W  8

typedef void (*shell_command_fn)(int argc, char **argv);

typedef struct {
    const char *name;
    const char *description;
    shell_command_fn function;
} shell_command_t;

static char shell_history[SHELL_HISTORY][SHELL_LINE_SIZE];
static unsigned int shell_history_count;
static unsigned int shell_history_head;

static char shell_line[SHELL_LINE_SIZE];
static unsigned int shell_length;
static unsigned int shell_cursor;
static uint8_t shell_prompt_row;

static char shell_args_buffer[SHELL_LINE_SIZE];

static void shell_print_prompt(void)
{
    os_set_color(10, 0);
    os_puts("AEGIS");
    os_set_color(11, 0);
    os_puts(" > ");
    os_set_color(15, 0);
}

/* Redraws the input line on its own row; the prompt row never moves while typing. */
static void shell_redraw(unsigned int previous_length)
{
    os_set_cursor(shell_prompt_row, 0);
    shell_print_prompt();

    for (unsigned int i = 0; i < shell_length; i++)
        os_putc(shell_line[i]);

    for (unsigned int i = shell_length; i < previous_length; i++)
        os_putc(' ');

    os_set_cursor(shell_prompt_row, (uint8_t)(SHELL_PROMPT_W + shell_cursor));
}

static void shell_history_add(const char *line)
{
    if (!line || !line[0])
        return;

    if (shell_history_count) {
        unsigned int last =
            (shell_history_head + SHELL_HISTORY - 1) %
            SHELL_HISTORY;

        if (u_strcmp(shell_history[last], line) == 0)
            return;
    }

    u_strncpy(
        shell_history[shell_history_head],
        line,
        SHELL_LINE_SIZE - 1
    );

    shell_history_head =
        (shell_history_head + 1) % SHELL_HISTORY;

    if (shell_history_count < SHELL_HISTORY)
        shell_history_count++;
}

static void shell_history_get(unsigned int position)
{
    unsigned int oldest =
        (shell_history_head + SHELL_HISTORY -
         shell_history_count) % SHELL_HISTORY;

    unsigned int index =
        (oldest + position) % SHELL_HISTORY;

    u_strncpy(
        shell_line,
        shell_history[index],
        SHELL_LINE_SIZE - 1
    );

    shell_length = (unsigned int)u_strlen(shell_line);
    shell_cursor = shell_length;
}

static int shell_read_line(char *buffer, size_t capacity)
{
    if (!buffer || capacity < 2)
        return -1;

    shell_length = 0;
    shell_cursor = 0;

    unsigned int old_length = 0;

    int history_position = -1;
    char saved_line[SHELL_LINE_SIZE];

    u_memset(saved_line, 0, sizeof(saved_line));
    u_memset(shell_line, 0, sizeof(shell_line));

    /* Start the prompt on a fresh line so it never overwrites command output. */
    uint8_t row = 0;
    uint8_t col = 0;

    os_get_cursor(&row, &col);
    if (col != 0)
        os_putc('\n');

    os_get_cursor(&row, &col);
    shell_prompt_row = row;

    shell_print_prompt();

    for (;;) {
        int key = os_getc();

        if (key == KEY_ENTER) {
            os_putc('\n');

            shell_line[shell_length] = '\0';

            shell_history_add(shell_line);

            u_strncpy(buffer, shell_line, capacity - 1);
            buffer[capacity - 1] = '\0';

            return (int)shell_length;
        }

        if (key == KEY_BACKSPACE) {
            if (shell_cursor > 0) {
                for (unsigned int i = shell_cursor - 1;
                     i < shell_length - 1; i++)
                    shell_line[i] = shell_line[i + 1];

                shell_length--;
                shell_cursor--;
                shell_line[shell_length] = '\0';

                shell_redraw(old_length);
                old_length = shell_length;
            }

            continue;
        }

        if (key == KEY_DELETE) {
            if (shell_cursor < shell_length) {
                for (unsigned int i = shell_cursor;
                     i < shell_length - 1; i++)
                    shell_line[i] = shell_line[i + 1];

                shell_length--;
                shell_line[shell_length] = '\0';

                shell_redraw(old_length);
                old_length = shell_length;
            }

            continue;
        }

        if (key == KEY_LEFT) {
            if (shell_cursor > 0)
                shell_cursor--;

            os_set_cursor(shell_prompt_row,
                          (uint8_t)(SHELL_PROMPT_W + shell_cursor));
            continue;
        }

        if (key == KEY_RIGHT) {
            if (shell_cursor < shell_length)
                shell_cursor++;

            os_set_cursor(shell_prompt_row,
                          (uint8_t)(SHELL_PROMPT_W + shell_cursor));
            continue;
        }

        if (key == KEY_UP) {
            if (shell_history_count &&
                history_position < (int)shell_history_count - 1) {

                if (history_position == -1)
                    u_strncpy(saved_line, shell_line,
                              SHELL_LINE_SIZE - 1);

                history_position++;

                shell_history_get(
                    shell_history_count - 1 -
                    (unsigned int)history_position
                );

                shell_redraw(old_length);
                old_length = shell_length;
            }

            continue;
        }

        if (key == KEY_DOWN) {
            if (history_position >= 0) {
                history_position--;

                if (history_position == -1) {
                    u_strncpy(
                        shell_line,
                        saved_line,
                        SHELL_LINE_SIZE - 1
                    );

                    shell_length =
                        (unsigned int)u_strlen(shell_line);

                    shell_cursor = shell_length;
                } else {
                    shell_history_get(
                        shell_history_count - 1 -
                        (unsigned int)history_position
                    );
                }

                shell_redraw(old_length);
                old_length = shell_length;
            }

            continue;
        }

        if (key == KEY_TAB)
            continue;

        if (key >= 32 && key <= 126 &&
            shell_length < SHELL_MAX_INPUT &&
            shell_length < capacity - 1) {

            for (unsigned int i = shell_length;
                 i > shell_cursor; i--)
                shell_line[i] = shell_line[i - 1];

            shell_line[shell_cursor] = (char)key;

            shell_length++;
            shell_cursor++;

            shell_line[shell_length] = '\0';

            shell_redraw(old_length);
            old_length = shell_length;
        }
    }
}

static int shell_tokenize(char *line, char **argv, int max_args)
{
    int argc = 0;

    while (*line && argc < max_args) {
        while (*line == ' ' || *line == '\t')
            line++;

        if (!*line)
            break;

        argv[argc++] = line;

        while (*line && *line != ' ' && *line != '\t')
            line++;

        if (*line)
            *line++ = '\0';
    }

    return argc;
}

static void shell_cmd_help(int argc, char **argv);
static void shell_cmd_clear(int argc, char **argv);
static void shell_cmd_echo(int argc, char **argv);
static void shell_cmd_mem(int argc, char **argv);
static void shell_cmd_uptime(int argc, char **argv);
static void shell_cmd_ls(int argc, char **argv);
static void shell_cmd_cat(int argc, char **argv);
static void shell_cmd_write(int argc, char **argv);
static void shell_cmd_touch(int argc, char **argv);
static void shell_cmd_rm(int argc, char **argv);
static void shell_cmd_hexdump(int argc, char **argv);
static void shell_cmd_format(int argc, char **argv);
static void shell_cmd_df(int argc, char **argv);
static void shell_cmd_calc(int argc, char **argv);
static void shell_cmd_reboot(int argc, char **argv);
static void shell_cmd_shutdown(int argc, char **argv);

static const shell_command_t shell_commands[] = {
    {"help", "Display available commands", shell_cmd_help},
    {"clear", "Clear the screen", shell_cmd_clear},
    {"echo", "Print text", shell_cmd_echo},
    {"mem", "Display memory information", shell_cmd_mem},
    {"uptime", "Display system uptime", shell_cmd_uptime},
    {"ls", "List filesystem files", shell_cmd_ls},
    {"cat", "Display file contents", shell_cmd_cat},
    {"write", "Write text into a file", shell_cmd_write},
    {"touch", "Create an empty file", shell_cmd_touch},
    {"rm", "Delete a file", shell_cmd_rm},
    {"hexdump", "Display file in hexadecimal", shell_cmd_hexdump},
    {"format", "Format the filesystem", shell_cmd_format},
    {"df", "Display filesystem capacity", shell_cmd_df},
    {"calc", "Calculate an expression", shell_cmd_calc},
    {"reboot", "Restart the computer", shell_cmd_reboot},
    {"shutdown", "Power off the computer", shell_cmd_shutdown}
};

static const unsigned int shell_command_count =
    sizeof(shell_commands) / sizeof(shell_commands[0]);

static void shell_cmd_help(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    os_set_color(11, 0);
    os_puts("\nAEGIS COMMAND REFERENCE\n");
    os_set_color(15, 0);

    for (unsigned int i = 0; i < shell_command_count; i++) {
        os_puts("  ");
        os_puts(shell_commands[i].name);
        os_puts(" - ");
        os_puts(shell_commands[i].description);
        os_putc('\n');
    }

    os_puts("\n");
}

static void shell_cmd_clear(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    os_clear();
}

static void shell_cmd_echo(int argc, char **argv)
{
    for (int i = 1; i < argc; i++) {
        if (i > 1)
            os_putc(' ');

        os_puts(argv[i]);
    }

    os_putc('\n');
}

static void shell_cmd_mem(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    size_t total = os_mem_total();
    size_t free = os_mem_free();

    u_printf("\nTotal memory: %u KB\n",
             (unsigned int)(total / 1024));

    u_printf("Free memory:  %u KB\n",
             (unsigned int)(free / 1024));

    u_printf("Used memory:  %u KB\n",
             (unsigned int)((total - free) / 1024));
}

static void shell_cmd_uptime(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    uint64_t seconds = os_ticks() / 100;

    u_printf("Uptime: %lu seconds\n",
             (unsigned long)seconds);
}

static void shell_list_callback(const char *name, size_t size)
{
    os_puts("  ");
    os_puts(name);
    os_puts("  ");

    u_printf("%u bytes\n", (unsigned int)size);
}

static void shell_cmd_ls(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    os_puts("\nFILES\n");

    int result = fs_list(shell_list_callback);

    if (result < 0)
        os_puts("Filesystem unavailable.\n");
    else if (result == 0)
        os_puts("Directory is empty.\n");
    else
        u_printf("\n%d file(s)\n", result);
}

static void shell_cmd_cat(int argc, char **argv)
{
    if (argc < 2) {
        os_puts("Usage: cat <name>\n");
        return;
    }

    long size = fs_size(argv[1]);

    if (size < 0) {
        os_puts("File not found.\n");
        return;
    }

    char *buffer = (char *)os_alloc((size_t)size + 1);

    if (!buffer) {
        os_puts("Out of memory.\n");
        return;
    }

    long result = fs_read(argv[1], buffer, (size_t)size);

    if (result < 0) {
        os_puts("Read error.\n");
    } else {
        for (long i = 0; i < result; i++)
            os_putc(buffer[i]);

        if (!result || buffer[result - 1] != '\n')
            os_putc('\n');
    }

    os_free(buffer);
}

static void shell_cmd_write(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    /*
     * Parse the original command rather than tokenized arguments,
     * preserving spaces in the file content.
     */
    char *line = shell_args_buffer;

    while (*line == ' ' || *line == '\t')
        line++;

    if (u_strncmp(line, "write", 5) != 0 ||
        (line[5] != ' ' && line[5] != '\t')) {
        os_puts("Usage: write <name> <text>\n");
        return;
    }

    line += 5;

    while (*line == ' ' || *line == '\t')
        line++;

    char *name = line;

    while (*line && *line != ' ' && *line != '\t')
        line++;

    if (!*line) {
        os_puts("Usage: write <name> <text>\n");
        return;
    }

    *line++ = '\0';

    while (*line == ' ' || *line == '\t')
        line++;

    if (!*name || !*line) {
        os_puts("Usage: write <name> <text>\n");
        return;
    }

    if (fs_size(name) < 0) {
        if (fs_create(name) != 0) {
            os_puts("Cannot create file.\n");
            return;
        }
    }

    size_t len = u_strlen(line);

    if (fs_write(name, line, len) != 0) {
        os_puts("Write failed.\n");
        return;
    }

    os_puts("File written successfully.\n");
}

static void shell_cmd_touch(int argc, char **argv)
{
    if (argc < 2) {
        os_puts("Usage: touch <name>\n");
        return;
    }

    if (fs_create(argv[1]) == 0)
        os_puts("File created.\n");
    else
        os_puts("Cannot create file.\n");
}

static void shell_cmd_rm(int argc, char **argv)
{
    if (argc < 2) {
        os_puts("Usage: rm <name>\n");
        return;
    }

    if (fs_delete(argv[1]) == 0)
        os_puts("File deleted.\n");
    else
        os_puts("Cannot delete file.\n");
}

static void shell_cmd_hexdump(int argc, char **argv)
{
    if (argc < 2) {
        os_puts("Usage: hexdump <name>\n");
        return;
    }

    long size = fs_size(argv[1]);

    if (size < 0) {
        os_puts("File not found.\n");
        return;
    }

    if (!size) {
        os_puts("Empty file.\n");
        return;
    }

    uint8_t *buffer = (uint8_t *)os_alloc((size_t)size);

    if (!buffer) {
        os_puts("Out of memory.\n");
        return;
    }

    long result = fs_read(argv[1], buffer, (size_t)size);

    if (result < 0) {
        os_puts("Read error.\n");
        os_free(buffer);
        return;
    }

    for (long i = 0; i < result; i += 16) {
        u_printf("%x  ", (unsigned int)i);

        for (int j = 0; j < 16; j++) {
            if (i + j < result)
                u_printf("%x ", (unsigned int)buffer[i + j]);
            else
                os_puts("   ");
        }

        os_puts(" |");

        for (int j = 0; j < 16 && i + j < result; j++) {
            uint8_t c = buffer[i + j];

            os_putc(c >= 32 && c <= 126 ? (char)c : '.');
        }

        os_puts("|\n");
    }

    os_free(buffer);
}

static void shell_cmd_format(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    os_set_color(14, 0);
    os_puts("WARNING: Formatting destroys all filesystem data.\n");
    os_set_color(15, 0);

    os_puts("Type format-confirm to continue.\n");
}

static void shell_cmd_df(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    size_t free = fs_free_space();

    if (!free) {
        os_puts("Filesystem unavailable or full.\n");
        return;
    }

    u_printf("Free filesystem space: %u KB\n",
             (unsigned int)(free / 1024));

    u_printf("Free blocks: %u\n",
             (unsigned int)(free / 4096));
}

static void shell_cmd_calc(int argc, char **argv)
{
    if (argc != 4) {
        os_puts("Usage: calc <a> <op> <b>\n");
        return;
    }

    int a = u_atoi(argv[1]);
    int b = u_atoi(argv[3]);
    int result = 0;

    char op = argv[2][0];

    if (argv[2][1] != '\0') {
        os_puts("Invalid operator.\n");
        return;
    }

    switch (op) {
    case '+':
        result = a + b;
        break;

    case '-':
        result = a - b;
        break;

    case '*':
        result = a * b;
        break;

    case '/':
        if (!b) {
            os_puts("Division by zero.\n");
            return;
        }

        result = a / b;
        break;

    case '%':
        if (!b) {
            os_puts("Modulo by zero.\n");
            return;
        }

        result = a % b;
        break;

    default:
        os_puts("Unsupported operator.\n");
        return;
    }

    u_printf("%d\n", result);
}

static void shell_cmd_reboot(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    os_puts("Restarting AEGIS...\n");
    os_sleep_ms(250);
    os_reboot();
}

static void shell_cmd_shutdown(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    os_puts("Shutting down AEGIS...\n");
    os_sleep_ms(250);
    os_shutdown();
}

static void shell_execute(const char *line)
{
    if (!line || !line[0])
        return;

    u_strncpy(
        shell_args_buffer,
        line,
        SHELL_LINE_SIZE - 1
    );

    shell_args_buffer[SHELL_LINE_SIZE - 1] = '\0';

    /*
     * write must see the original text (spaces are part of the content),
     * so it is handled before tokenization modifies the buffer.
     */
    if (u_strncmp(shell_args_buffer, "write ", 6) == 0 ||
        u_strncmp(shell_args_buffer, "write\t", 6) == 0) {
        shell_cmd_write(0, (char **)0);
        return;
    }

    char *argv[SHELL_ARGS];

    int argc = shell_tokenize(
        shell_args_buffer,
        argv,
        SHELL_ARGS
    );

    if (!argc)
        return;

    /*
     * Handle formatting confirmation separately.
     */
    if (u_strcmp(argv[0], "format-confirm") == 0) {
        if (argc != 1) {
            os_puts("Invalid command.\n");
            return;
        }

        if (fs_format() == 0)
            os_puts("Filesystem formatted successfully.\n");
        else
            os_puts("Filesystem formatting failed.\n");

        return;
    }

    for (unsigned int i = 0; i < shell_command_count; i++) {
        if (u_strcmp(argv[0], shell_commands[i].name) == 0) {
            shell_commands[i].function(argc, argv);
            return;
        }
    }

    os_set_color(12, 0);
    os_puts("Unknown command: ");
    os_puts(argv[0]);
    os_putc('\n');
    os_set_color(15, 0);
}

void shell_run(void)
{
    char input[SHELL_LINE_SIZE];

    for (;;) {
        ui_status_bar();

        if (shell_read_line(input, sizeof(input)) < 0)
            continue;

        shell_execute(input);
    }
}
