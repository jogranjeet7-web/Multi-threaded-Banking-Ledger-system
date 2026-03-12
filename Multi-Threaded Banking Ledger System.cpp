#include <iostream>
#include <vector>
#include <thread>
#include <mutex>
#include <stdexcept>
#include <iomanip>

class BankAccount {
private:
    double balance;
    std::mutex mtx;

public:
    explicit BankAccount(double initial_balance) : balance(initial_balance) {
        if (initial_balance < 0) {
            throw std::invalid_argument("Initial balance cannot be negative.");
        }
    }

    // Thread-safe deposit with basic error checking
    void deposit(double amount) {
        if (amount <= 0) return; 

        // lock_guard is safe: it unlocks even if an exception occurs
        std::lock_guard<std::mutex> lock(mtx);
        balance += amount;
    }

    // Thread-safe withdrawal with validation
    bool withdraw(double amount) {
        if (amount <= 0) return false;

        std::lock_guard<std::mutex> lock(mtx);
        if (balance >= amount) {
            balance -= amount;
            return true;
        }
        return false; // Insufficient funds
    }

    // Thread-safe balance retrieval
    double getBalance() {
        std::lock_guard<std::mutex> lock(mtx);
        return balance;
    }
};

// Simulation function
void simulateTransactions(BankAccount& account, int transactions_per_thread) {
    for (int i = 0; i < transactions_per_thread; ++i) {
        account.deposit(1.0); 
    }
}

int main() {
    try {
        const double INITIAL_FUNDS = 1000.0;
        const int NUM_THREADS = 10;
        const int TRANS_PER_THREAD = 10000;

        BankAccount myAccount(INITIAL_FUNDS);
        std::vector<std::thread> threads;

        std::cout << "--- JPMC Ledger Simulation ---" << std::endl;
        std::cout << "Launching " << NUM_THREADS << " threads..." << std::endl;

        // Reserve memory for threads to avoid re-allocations
        threads.reserve(NUM_THREADS);

        for (int i = 0; i < NUM_THREADS; ++i) {
            threads.emplace_back(simulateTransactions, std::ref(myAccount), TRANS_PER_THREAD);
        }

        // Join threads (Synchronize)
        for (auto& t : threads) {
            if (t.joinable()) {
                t.join();
            }
        }

        // Final Verification
        double expected = INITIAL_FUNDS + (NUM_THREADS * TRANS_PER_THREAD);
        double actual = myAccount.getBalance();

        std::cout << std::fixed << std::setprecision(2);
        std::cout << "Execution Complete." << std::endl;
        std::cout << "Expected Balance: " << expected << std::endl;
        std::cout << "Actual Balance:   " << actual << std::endl;

        if (actual == expected) {
            std::cout << "SUCCESS: Ledger is consistent." << std::endl;
        } else {
            std::cerr << "FAILURE: Data corruption detected!" << std::endl;
        }

    } catch (const std::exception& e) {
        std::cerr << "System Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}