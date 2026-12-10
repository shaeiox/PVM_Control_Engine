// Test-only entry point. Production pce never accepts alternate config owners.
#include <pvm/cli/Application.hpp>
#include <pvm/logging/Logger.hpp>
#include <iostream>
#include <unistd.h>
#include <sys/stat.h>
int main(int argc, char* argv[]) {
    if (argc < 3) return 2;
    struct stat configStat{};
    uid_t owner = ::stat(argv[1], &configStat) == 0 ? configStat.st_uid : ::geteuid();
    pvm::LogSettings settings(argv[1], owner);
    if (std::string(argv[2]) == "emit-test-records") {
        auto config = settings.load();
        auto& logger = pvm::Logger::instance();
        logger.initialize(config);
        for (int i = 0; i < 100; ++i) {
            logger.event(pvm::LogLevel::Info, "test.event", {{"index", i}, {"escaped", "quote\"\n\t\\"}});
        }
        return 0;
    }
    if (std::string(argv[2]) == "emit-large-record") {
        auto& logger = pvm::Logger::instance();
        logger.initialize(settings.load());
        pvm::LogFields fields;
        for (int i = 0; i < 100; ++i) fields.emplace_back("field" + std::to_string(i), std::string(5000, '\n'));
        logger.event(pvm::LogLevel::Info, "test.large", fields);
        return 0;
    }
    return pvm::runApplication(argc - 2, argv + 2, settings);
}
