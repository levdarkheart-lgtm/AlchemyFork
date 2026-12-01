// PPD-691/718: actual restoration body, real LLProcess and native dispositions.
// The executable reexecs only itself as a bounded closed-stdin/exit-2 child.
#include "linden_common.h"
#include "llapp.h"
#include "llapr.h"
#include "llerrorcontrol.h"
#include "llevents.h"
#include "llprocess.h"
#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <memory>
#include <signal.h>
#include <stdexcept>
#include <string>
#include <thread>
#include <unistd.h>
#include <utility>
#include <vector>

#if !LL_DARWIN
#error This fixture qualifies the native Darwin signal contract.
#endif

extern void default_unix_signal_handler(int, siginfo_t*, void*);
class LLAppViewerSDL
{
public:
    bool restoreErrorTrap();
};

namespace SignalOwnership
{
unsigned checks = 0, failures = 0, cases = 0;
void check(bool value, const char* expression, int line)
{
    ++checks;
    if (!value) { ++failures; std::cerr << line << ": " << expression << '\n'; }
}
#define CHECK(expression) SignalOwnership::check(bool(expression), #expression, __LINE__)
void require(bool value, const char* message)
{
    if (!value) throw std::runtime_error(message);
}

struct Fault
{
    int signal = 0;
    std::vector<int> attempts;
    void clear() { signal = 0; attempts.clear(); }
} fault;

int action(int signal, const struct sigaction* proposed, struct sigaction* previous)
{
    fault.attempts.push_back(signal);
    if (signal == fault.signal)
    {
        // Failed-call output is unspecified. Deliberately make it look like
        // an unchanged handler, so unchecked old-action comparison reports
        // success deterministically rather than depending on stack bytes.
        if (previous && proposed) *previous = *proposed;
        errno = EIO;
        return -1;
    }
    return ::sigaction(signal, proposed, previous);
}

struct Actions
{
    std::vector<std::pair<int, struct sigaction>> saved;
    Actions()
    {
        for (int signal = 1; signal < NSIG; ++signal)
        {
            if (signal == SIGKILL || signal == SIGSTOP) continue;
            struct sigaction current{};
            if (::sigaction(signal, nullptr, &current) == 0) saved.emplace_back(signal, current);
        }
    }
    ~Actions()
    {
        fault.clear();
        for (const auto& [signal, original] : saved)
            if (::sigaction(signal, &original, nullptr))
            { ++failures; std::cerr << "Unable to restore fixture disposition " << signal << '\n'; }
    }
};

struct sigaction read(int signal)
{
    struct sigaction result{};
    require(::sigaction(signal, nullptr, &result) == 0, "Unable to query disposition");
    return result;
}

bool same(const struct sigaction& left, const struct sigaction& right)
{
    if (left.sa_flags != right.sa_flags) return false;
    if (left.sa_flags & SA_SIGINFO)
    {
        if (left.sa_sigaction != right.sa_sigaction) return false;
    }
    else if (left.sa_handler != right.sa_handler) return false;
    for (int signal = 1; signal < NSIG; ++signal)
        if (sigismember(&left.sa_mask, signal) != sigismember(&right.sa_mask, signal)) return false;
    return true;
}

void dependencyHandler(int) {}
void installDependencyActions()
{
    struct sigaction pipe{};
    pipe.sa_handler = SIG_IGN;
    pipe.sa_flags = SA_RESTART;
    sigemptyset(&pipe.sa_mask);
    sigaddset(&pipe.sa_mask, SIGUSR1);
    require(::sigaction(SIGPIPE, &pipe, nullptr) == 0, "Unable to install ignored pipe action");
    struct sigaction child{};
    child.sa_handler = dependencyHandler;
    child.sa_flags = SA_RESTART | SA_NOCLDSTOP;
    sigemptyset(&child.sa_mask);
    sigaddset(&child.sa_mask, SIGUSR2);
    require(::sigaction(SIGCHLD, &child, nullptr) == 0, "Unable to install child action");
}
}

// Only the actual restoration method sees this injectable syscall boundary.
#define sigaction(...) SignalOwnership::action(__VA_ARGS__)
// @PRODUCTION_RESTORE@
#undef sigaction

namespace SignalOwnership
{
void preservedActions()
{
    ++cases;
    Actions restore;
    LLAppViewerSDL owner;
    owner.restoreErrorTrap(); // Establish all other owned handlers first.
    fault.clear();
    installDependencyActions();
    const auto pipe = read(SIGPIPE), child = read(SIGCHLD);
    for (int iteration = 0; iteration < 3; ++iteration)
    {
        CHECK(owner.restoreErrorTrap());
        CHECK(same(read(SIGPIPE), pipe));
        CHECK(same(read(SIGCHLD), child));
    }
    // Test a real broken-pipe syscall under the retained disposition.
    int descriptors[2];
    require(::pipe(descriptors) == 0, "Unable to make controlled pipe");
    ::close(descriptors[0]);
    const char byte = 'x';
    errno = 0;
    const auto wrote = ::write(descriptors[1], &byte, 1);
    const int error = errno;
    ::close(descriptors[1]);
    CHECK(wrote == -1);
    CHECK(error == EPIPE);
}

void fatalRestoration()
{
    ++cases;
    Actions restore;
    LLAppViewerSDL owner;
    owner.restoreErrorTrap();
    installDependencyActions();
    const auto pipe = read(SIGPIPE), child = read(SIGCHLD);
    for (int signal : {SIGABRT, SIGBUS, SIGFPE, SIGILL, SIGSEGV, SIGQUIT})
    {
        struct sigaction replaced{};
        replaced.sa_handler = dependencyHandler;
        sigemptyset(&replaced.sa_mask);
        require(::sigaction(signal, &replaced, nullptr) == 0, "Unable to stage fatal handler replacement");
        CHECK(!owner.restoreErrorTrap());
        const auto actual = read(signal);
        CHECK(actual.sa_flags & SA_SIGINFO);
        CHECK(actual.sa_sigaction == default_unix_signal_handler);
        CHECK(same(read(SIGPIPE), pipe));
        CHECK(same(read(SIGCHLD), child));
    }
}

void installationFailures()
{
    // Cover every retained signal, including aliases and the last call. A
    // failed install must not prevent later fatal/graceful/watchdog repairs.
    const std::vector<int> retained{SIGABRT, SIGALRM, SIGBUS, SIGFPE, SIGHUP,
        SIGILL, SIGSEGV, SIGSYS, LL_HEARTBEAT_SIGNAL, LL_SMACKDOWN_SIGNAL,
        SIGUSR2, SIGTERM, SIGINT, SIGQUIT};
    for (int failed_signal : retained)
    {
        ++cases;
        Actions restore;
        LLAppViewerSDL owner;
        owner.restoreErrorTrap();
        fault.clear();
        fault.signal = failed_signal;
        CHECK(!owner.restoreErrorTrap());
        for (int signal : retained)
            CHECK(std::find(fault.attempts.begin(), fault.attempts.end(), signal) != fault.attempts.end());
        fault.clear();
        CHECK(owner.restoreErrorTrap());
    }
}

template<class Ready> void pumpUntil(Ready ready, const char* message)
{
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!ready() && std::chrono::steady_clock::now() < deadline)
    {
        LLEventPumps::instance().obtain("mainloop").post(LLSD());
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    require(ready(), message);
}

void realProcess(const std::string& executable)
{
    ++cases;
    Actions restore;
    LLAppViewerSDL owner;
    owner.restoreErrorTrap();
    fault.clear();
    LLProcess::Params params;
    params.executable = executable;
    params.args.add("--closed-stdin-child");
    params.autokill = false; // No extra guardian; this fixture owns cleanup.
    params.attached = true;
    params.files.add(LLProcess::FileParam("pipe"));
    params.files.add(LLProcess::FileParam("pipe"));
    auto process = LLProcess::create(params);
    require(process && process->isRunning(), "Controlled LLProcess did not launch");
    auto& output = process->getReadPipe(LLProcess::STDOUT);
    pumpUntil([&] { return output.contains("ready\n"); }, "Child did not close stdin/readiness timed out");
    const auto pipe = read(SIGPIPE), child = read(SIGCHLD);
    CHECK(pipe.sa_handler == SIG_IGN);
    CHECK(child.sa_handler != SIG_DFL && child.sa_handler != SIG_IGN);
    CHECK(child.sa_flags & SA_RESTART);
    for (int iteration = 0; iteration < 3; ++iteration)
    {
        CHECK(owner.restoreErrorTrap());
        CHECK(same(read(SIGPIPE), pipe));
        CHECK(same(read(SIGCHLD), child));
    }
    bool write_failed = false;
    auto recorder = LLError::addGenericRecorder([&](LLError::ELevel, const std::string& message)
    {
        write_failed |= message.find("Write error on ") != std::string::npos;
    });
    struct RemoveRecorder
    {
        LLError::RecorderPtr value;
        ~RemoveRecorder() { LLError::removeRecorder(value); }
    } remove{recorder};
    process->getWritePipe().get_ostream() << "closed-stdin probe" << std::endl;
    pumpUntil([&] { return write_failed; }, "Closed child stdin did not produce the real write-error completion");
    CHECK(process->isRunning());
    require(::kill(process->getProcessID(), SIGUSR1) == 0, "Unable to release controlled child");
    pumpUntil([&] { return !process->isRunning(); }, "Child exit did not settle through LLProcess");
    CHECK(process->getStatus().mState == LLProcess::EXITED);
    CHECK(process->getStatus().mData == 2); // ECHILD's synthesized zero must not pass.
    CHECK(output.getline() == "ready");
    process.reset(); // Destroy Asio registrations before restoring dispositions.
}

void bypass()
{
    ++cases;
    Actions restore;
    installDependencyActions();
    struct sigaction replaced{};
    replaced.sa_handler = dependencyHandler;
    sigemptyset(&replaced.sa_mask);
    require(::sigaction(SIGABRT, &replaced, nullptr) == 0, "Unable to stage bypass control");
    const auto pipe = read(SIGPIPE), child = read(SIGCHLD), fatal = read(SIGABRT);
    fault.clear();
    fault.signal = SIGABRT;
    LLAppViewerSDL owner;
    CHECK(owner.restoreErrorTrap());
    CHECK(fault.attempts.empty());
    CHECK(same(read(SIGPIPE), pipe));
    CHECK(same(read(SIGCHLD), child));
    CHECK(same(read(SIGABRT), fatal));
}

void childExit(int) { ::_exit(2); }
int closedChild()
{
    struct sigaction release{};
    release.sa_handler = childExit;
    sigemptyset(&release.sa_mask);
    if (::sigaction(SIGUSR1, &release, nullptr) || ::close(STDIN_FILENO)) return 90;
    constexpr char ready[] = "ready\n";
    if (::write(STDOUT_FILENO, ready, sizeof(ready) - 1) != sizeof(ready) - 1) return 91;
    // Bound a parent failure independently of its attached-child cleanup.
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    while (std::chrono::steady_clock::now() < deadline) ::usleep(10000);
    return 92;
}
}

int main(int argc, char** argv)
{
    if (argc == 2 && std::string(argv[1]) == "--closed-stdin-child") return SignalOwnership::closedChild();
    ll_init_apr();
    LLError::initForApplication(".", ".", false);
    LLError::setDefaultLevel(LLError::LEVEL_WARN);
    try
    {
#if AL_SENTRY
        SignalOwnership::bypass();
#else
        SignalOwnership::preservedActions();
        SignalOwnership::fatalRestoration();
        SignalOwnership::installationFailures();
        SignalOwnership::realProcess(std::filesystem::canonical(argv[0]).string());
#endif
    }
    catch (const std::exception& error)
    { ++SignalOwnership::failures; std::cerr << "signal ownership fixture: " << error.what() << '\n'; }
    std::cout << "signal handler ownership: " << SignalOwnership::cases << " cases, "
              << SignalOwnership::checks << " checks, " << SignalOwnership::failures << " failures\n";
    return SignalOwnership::failures ? 1 : 0;
}
