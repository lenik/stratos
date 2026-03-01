#ifndef STRATOS_CLI_COMMAND_HPP
#define STRATOS_CLI_COMMAND_HPP
namespace stratos::cli {
class Command {
public:
    virtual ~Command() = default;
    virtual int execute(int argc, char* argv[]) { return 0; }
};
}
#endif
