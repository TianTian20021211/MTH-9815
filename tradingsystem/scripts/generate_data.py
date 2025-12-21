#!/usr/bin/env python3
"""
Data generation script for trading system
Generates prices.txt, trades.txt, marketdata.txt, and inquiries.txt

@author Tian Tian
@course MTH 9815 - Software Engineering for Finance
@institution Baruch College, MFE Program
"""

import datetime
import random

# Bond data: CUSIP, Ticker, Coupon, Tenor
BONDS = {
    "2Y": {"cusip": "912828XJ8", "ticker": "T", "coupon": 4.625},
    "3Y": {"cusip": "912828XK5", "ticker": "T", "coupon": 4.75},
    "5Y": {"cusip": "912828XL3", "ticker": "T", "coupon": 4.875},
    "7Y": {"cusip": "912828XM1", "ticker": "T", "coupon": 5.0},
    "10Y": {"cusip": "912828XN9", "ticker": "T", "coupon": 5.125},
    "20Y": {"cusip": "912828XP4", "ticker": "T", "coupon": 5.25},
    "30Y": {"cusip": "912828XQ2", "ticker": "T", "coupon": 5.375},
}

def fractional_to_decimal(fractional_str):
    """Convert fractional notation to decimal"""
    if '-' not in fractional_str:
        return float(fractional_str)
    
    parts = fractional_str.split('-')
    whole = int(parts[0])
    fraction = parts[1]
    
    has_plus = fraction.endswith('+')
    if has_plus:
        fraction = fraction[:-1]
    
    xy = int(fraction[:2]) if len(fraction) >= 2 else 0
    z = 4 if has_plus else (int(fraction[2]) if len(fraction) > 2 else 0)
    
    return whole + (xy / 32.0) + (z / 256.0)

def decimal_to_fractional(decimal):
    """Convert decimal to fractional notation"""
    whole = int(decimal)
    fractional = decimal - whole
    
    total_256ths = int(round(fractional * 256))
    xy = total_256ths // 8
    z = total_256ths % 8
    
    if z == 4:
        return f"{whole}-{xy:02d}+"
    elif z == 0:
        return f"{whole}-{xy:02d}"
    else:
        return f"{whole}-{xy:02d}{z}"

def get_timestamp():
    """Get current timestamp with millisecond precision"""
    now = datetime.datetime.now()
    return now.strftime("%Y-%m-%d %H:%M:%S.%f")[:-3]

def generate_prices():
    """Generate prices.txt: 1,000,000 prices for each of 7 securities"""
    import os
    os.makedirs("data", exist_ok=True)
    print("Generating prices.txt...")
    with open("data/prices.txt", "w") as f:
        for tenor, bond_data in BONDS.items():
            cusip = bond_data["cusip"]
            price = 99.0
            direction = 1  # 1 for up, -1 for down
            smallest_tick = 1.0 / 256.0
            
            for i in range(1000000):
                # Oscillate between 99 and 101
                if price >= 101.0:
                    direction = -1
                elif price <= 99.0:
                    direction = 1
                
                price += direction * smallest_tick
                price = round(price / smallest_tick) * smallest_tick
                
                # Bid/offer spread oscillates between 1/128 and 1/64
                spread_base = 1.0 / 128.0
                spread_variation = (i % 2) * (1.0 / 256.0)
                spread = spread_base + spread_variation
                
                fractional_price = decimal_to_fractional(price)
                fractional_spread = decimal_to_fractional(spread)
                
                f.write(f"{cusip} {get_timestamp()} {price:.8f} {spread:.8f}\n")
    
    print("Generated prices.txt")

def generate_trades():
    """Generate trades.txt: 10 trades for each security"""
    import os
    os.makedirs("data", exist_ok=True)
    print("Generating trades.txt...")
    books = ["TRSY1", "TRSY2", "TRSY3"]
    quantities = [1000000, 2000000, 3000000, 4000000, 5000000]
    
    with open("data/trades.txt", "w") as f:
        trade_id = 1
        for tenor, bond_data in BONDS.items():
            cusip = bond_data["cusip"]
            
            for i in range(10):
                # Alternate between BUY and SELL
                side = "BUY" if i % 2 == 0 else "SELL"
                # Price oscillates: 99.0 for BUY, 100.0 for SELL
                price = 99.0 if side == "BUY" else 100.0
                # Cycle through quantities
                quantity = quantities[i % len(quantities)]
                # Cycle through books
                book = books[i % len(books)]
                
                f.write(f"TRADE{trade_id:06d} {cusip} {get_timestamp()} {price:.2f} {book} {quantity} {side}\n")
                trade_id += 1
    
    print("Generated trades.txt")

def generate_marketdata():
    """Generate marketdata.txt: 1,000,000 order book updates for each security"""
    import os
    os.makedirs("data", exist_ok=True)
    print("Generating marketdata.txt...")
    with open("data/marketdata.txt", "w") as f:
        for tenor, bond_data in BONDS.items():
            cusip = bond_data["cusip"]
            mid_price = 100.0
            direction = 1
            smallest_tick = 1.0 / 256.0
            
            # Spread cycle: 1/128, 1/64, 3/128, 1/32, then back
            spread_levels = [1.0/128.0, 1.0/64.0, 3.0/128.0, 1.0/32.0]
            spread_index = 0
            
            for i in range(1000000):
                # Update mid price
                if mid_price >= 101.0:
                    direction = -1
                elif mid_price <= 99.0:
                    direction = 1
                
                mid_price += direction * smallest_tick
                mid_price = round(mid_price / smallest_tick) * smallest_tick
                
                # Update spread cycle
                if i % 4 == 0:
                    spread_index = (spread_index + 1) % len(spread_levels)
                
                top_spread = spread_levels[spread_index]
                
                # Create 5 levels on each side
                bid_stack = []
                offer_stack = []
                
                sizes = [10000000, 20000000, 30000000, 40000000, 50000000]
                
                for level in range(5):
                    # Bid prices decrease, offer prices increase
                    bid_price = mid_price - (top_spread / 2.0) - (level * smallest_tick)
                    offer_price = mid_price + (top_spread / 2.0) + (level * smallest_tick)
                    
                    bid_stack.append((bid_price, sizes[level]))
                    offer_stack.append((offer_price, sizes[level]))
                
                # Write order book
                f.write(f"{cusip} {get_timestamp()}")
                for bid_price, qty in bid_stack:
                    f.write(f" {bid_price:.8f} {qty}")
                for offer_price, qty in offer_stack:
                    f.write(f" {offer_price:.8f} {qty}")
                f.write("\n")
    
    print("Generated marketdata.txt")

def generate_inquiries():
    """Generate inquiries.txt: 10 inquiries for each security"""
    import os
    os.makedirs("data", exist_ok=True)
    print("Generating inquiries.txt...")
    with open("data/inquiries.txt", "w") as f:
        inquiry_id = 1
        for tenor, bond_data in BONDS.items():
            cusip = bond_data["cusip"]
            
            for i in range(10):
                # Alternate between BUY and SELL
                side = "BUY" if i % 2 == 0 else "SELL"
                quantity = random.randint(1000000, 10000000)
                price = 100.0  # Initial price
                state = "RECEIVED"
                
                f.write(f"INQ{inquiry_id:06d} {cusip} {get_timestamp()} {side} {quantity} {price:.2f} {state}\n")
                inquiry_id += 1
    
    print("Generated inquiries.txt")

if __name__ == "__main__":
    print("Generating trading system data files...")
    generate_prices()
    generate_trades()
    generate_marketdata()
    generate_inquiries()
    print("All data files generated successfully!")

