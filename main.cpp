// algo-trading-us: US market-maker PAPER trading engine (C++17).
// Instruments: SPY, QQQ, AAPL, NVDA, TSLA.
// Key idea: exactly 1 order per minute, in sequence.
// Commission-free model; only SEC + FINRA sell-side fees apply.
// Simulation only - no broker connection, no API keys, no real orders.
// Build: g++ -std=c++17 -O2 -o market_maker main.cpp && ./market_maker
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>

// US regulatory fee model (approximations for paper trading).
struct Fees { double commission, sec, finra, total; };
Fees usFees(double proceeds, int shares, bool isSell) {
    Fees f{};
    f.commission = 0.0;                                   // commission-free
    f.sec = isSell ? proceeds * 0.0000278 : 0.0;          // SEC Section 31 fee
    f.finra = isSell ? std::min(8.30, shares * 0.000166) : 0.0;  // FINRA TAF
    f.total = f.commission + f.sec + f.finra;
    return f;
}

struct Instrument { std::string symbol; double price; int shares; double volatility; int inventory = 0; };

class MarketMaker {
public:
    // Fair-value model: drift-adjusted price used as quoting centre.
    static double modelPrice(const Instrument& in) {
        return in.price * (1.0 + 0.0001);  // small model edge
    }
    // Smart spread: widens with volatility, always covers round-trip fees.
    static double smartHalfSpread(const Instrument& in) {
        double feeCover = usFees(in.price * in.shares, in.shares, true).total / in.shares;
        return std::max(in.price * (0.0005 + in.volatility), feeCover + 0.01);
    }
    // One order per minute, in sequence: alternate BUY quote / SELL quote.
    void minuteStep(Instrument& in, int minute) {
        double fair = modelPrice(in);
        double half = smartHalfSpread(in);
        double skew = -in.inventory * 0.001;              // inventory control
        bool buy = (minute % 2 == 0);
        double quote = (buy ? fair - half : fair + half) + skew;  // bid / ask
        Fees f = usFees(quote * in.shares, in.shares, !buy);
        double notional = quote * in.shares;
        if (buy) { in.inventory += in.shares; cash_ -= notional + f.total; }
        else { in.inventory -= in.shares; cash_ += notional - f.total; }
        totalFees_ += f.total; ++orders_;
        std::cout << "min " << std::setw(2) << minute << " " << std::setw(5) << in.symbol
                  << (buy ? " BUY  @ $" : " SELL @ $") << std::fixed << std::setprecision(2) << quote
                  << " spread=$" << 2 * half << " fees=$" << std::setprecision(4) << f.total
                  << " (commission $0, SEC $" << f.sec << ", FINRA $" << f.finra << ")\n";
    }
    void report() const {
        std::cout << "Orders placed: " << orders_ << " (1 per minute)\n"
                  << "Total fees paid: $" << std::fixed << std::setprecision(4) << totalFees_
                  << "\nCash: $" << std::setprecision(2) << cash_ << "\n";
    }
private:
    double cash_ = 100000.0, totalFees_ = 0.0;
    int orders_ = 0;
};

int main() {
    std::vector<Instrument> book = {
        {"SPY", 600.0, 20, 0.0004, 0},
        {"QQQ", 520.0, 20, 0.0005, 0},
        {"AAPL", 240.0, 40, 0.0006, 0},
        {"NVDA", 140.0, 60, 0.0009, 0},
        {"TSLA", 340.0, 30, 0.0010, 0},
    };
    std::mt19937 rng(11);
    std::normal_distribution<double> shock(0.0, 0.0007);
    MarketMaker mm;
    std::cout << "US paper market maker - 1 order/minute sequence\n";
    for (int minute = 0; minute < 30; ++minute) {          // 30 simulated minutes
        Instrument& in = book[minute % book.size()];       // rotate instruments
        in.price *= (1.0 + shock(rng));                    // simulated price
        mm.minuteStep(in, minute);                         // exactly 1 order
    }
    mm.report();
    std::cout << "Paper trading only - not financial advice.\n";
    return 0;
}
