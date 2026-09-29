#include "slipstream/config.h"
#include "slipstream/slipstream_engine.h"

#include <exception>
#include <iostream>

int main(int argc, char* argv[])
{
    try {
        Config config = parse_config(argc, argv);

        SlipstreamEngine engine{config};
        engine.run();
    }
    catch (const std::exception& e) {
        std::cerr << "Slipstream error: " << e.what() << '\n';
        return 1;
    }

    return 0;
}