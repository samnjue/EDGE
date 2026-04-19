#include "Core.h"
#include "core/FileSystem.h"
#include "core/Log.h"

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    if (edge::InitializeEDGE()) {
        edge::Run(); 
    }

    edge::ShutdownEDGE();
    
    return 0;
}