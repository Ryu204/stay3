funcdef void LogCallback(const string&in message);

[component]
class Session {
    int total;

    Session() {
        total = 0;
        print("Hello, world!");
    }

    void record(int amount) {
        total += amount;
    }

    int result() const {
        return total;
    }
}

int run(LogCallback@ log, int repetitions) {
    Session session;
    string greeting = "AngelScript is running in the host application.";

    if (log is null)
        return -1;

    log(greeting);
    log("Creating a script object and processing host input.");

    for (int i = 0; i < repetitions; i++) {
        session.record(i + 1);
        log("Processed an iteration.");
    }

    log("Execution completed.");
    return session.result();
}
