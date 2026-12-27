#include "os_api.h"
#include "ui/ui.h"
#include "shell/shell.h"
#include "fs/fs.h"

void upper_main(void)
{
    os_clear();

    ui_banner();

    os_set_color(11, 0);
    os_puts("Initializing filesystem...\n");
    os_set_color(15, 0);

    if (fs_mount() != 0) {
        os_set_color(14, 0);

        os_puts(
            "No filesystem found. "
            "Type 'format' to create one.\n"
        );

        os_set_color(15, 0);
    } else {
        os_set_color(10, 0);
        os_puts("Filesystem mounted successfully.\n");
        os_set_color(15, 0);
    }

    os_puts("\n");

    ui_status_bar();

    shell_run();

    /*
     * shell_run() never returns.
     */
    for (;;) {
        os_sleep_ms(1000);
    }
}
