#include "store.h"
#include "cli.h"

int main(void) {
    Store *store = store_create();
    if (!store) {
        fprintf(stderr, "Failed to initialize store.\n");
        return 1;
    }

    cli_run(store);

    store_destroy(store);
    return 0;
}
