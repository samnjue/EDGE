#include "Core.h"

int main(int argc, char* argv[]) {
    if (edge::InitializeEDGE()) {
        edge::Run(); 
    }

    edge::ShutdownEDGE();
    
    return 0;
}