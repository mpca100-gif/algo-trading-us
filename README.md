# algo-trading-us

US market **paper trading** engine written in C++17, with a market-maker strategy paced to keep costs minimal.

## Instruments
- SPY and QQQ (index ETFs)
- AAPL, NVDA and TSLA (large-cap equities)

## Features
- **1 order per minute** sequence logic — orders are deliberately paced, one per minute
- Commission-free trading model with the small regulatory fees that still apply:
  - SEC fee on sell orders (Section 31 fee)
  - FINRA Trading Activity Fee (TAF) on sell orders
- Pricing model for fair value + **smart spread**: the bid/ask spread widens with volatility and always covers round-trip fees
- Two-sided market making: buy (bid) below fair value, sell (ask) above fair value
- Inventory skew so the position stays balanced
- No API keys, passwords or personal data anywhere in the code

## Strategy
Each minute the engine values the instrument with its model, computes a smart spread, and places **one** order in sequence (alternating buy/sell quoting). With zero commissions, the only costs are the tiny SEC/FINRA sell-side fees, so most of the captured spread is kept — pacing to 1 order/minute also avoids over-trading and pattern-day-trading style churn in the simulation.

## Build & run
```bash
g++ -std=c++17 -O2 -o market_maker main.cpp
./market_maker
```

## Disclaimer
This is a **paper-trading / educational simulation only**. It does not connect to any US broker or exchange, does not place real orders, and uses simulated prices. Fee rates are approximations for modelling. Nothing here is financial advice. Trading involves risk of loss.
