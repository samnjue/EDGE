#include "Core.h"
#include "core/Log.h"

int main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    if (edge::InitializeEDGE()) {
        EDGE_LOG_INFO("--- ENTERING ENGINE MAIN LOOP ---");

        edge::Run();
    }

    edge::ShutdownEDGE();

    return 0;
}