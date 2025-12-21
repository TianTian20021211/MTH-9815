#!/bin/bash
# Script to view trading system results

echo "=== Trading System Results Viewer ==="
echo ""

# Check if output files exist
if [ ! -f "data/gui.txt" ] && [ ! -f "data/positions.txt" ] && [ ! -f "data/risk.txt" ]; then
    echo "❌ No output files found. Run the system first:"
    echo "   make run"
    exit 1
fi

echo "📊 Output Files Summary:"
echo "------------------------"
for file in gui.txt positions.txt risk.txt executions.txt streaming.txt allinquiries.txt; do
    if [ -f "data/$file" ]; then
        lines=$(wc -l < "data/$file" | tr -d ' ')
        size=$(ls -lh "data/$file" | awk '{print $5}')
        echo "  data/$file: $lines lines ($size)"
    fi
done

echo ""
echo "📈 Sample Data:"
echo "------------------------"

if [ -f "data/gui.txt" ]; then
    echo ""
    echo "GUI Service (first 5 price updates):"
    echo "------------------------------------"
    head -5 data/gui.txt | while IFS= read -r line; do
        echo "  $line"
    done
fi

if [ -f "data/positions.txt" ]; then
    echo ""
    echo "Positions (first 5 records):"
    echo "----------------------------"
    head -5 data/positions.txt | while IFS= read -r line; do
        echo "  $line"
    done
fi

if [ -f "data/risk.txt" ]; then
    echo ""
    echo "Risk Data (first 5 records):"
    echo "----------------------------"
    head -5 data/risk.txt | while IFS= read -r line; do
        echo "  $line"
    done
fi

if [ -f "data/executions.txt" ]; then
    echo ""
    echo "Executions (first 5 records):"
    echo "-----------------------------"
    head -5 data/executions.txt | while IFS= read -r line; do
        echo "  $line"
    done
fi

if [ -f "data/streaming.txt" ]; then
    echo ""
    echo "Price Streams (first 5 records):"
    echo "---------------------------------"
    head -5 data/streaming.txt | while IFS= read -r line; do
        echo "  $line"
    done
fi

if [ -f "data/allinquiries.txt" ]; then
    echo ""
    echo "Inquiries (first 5 records):"
    echo "----------------------------"
    head -5 data/allinquiries.txt | while IFS= read -r line; do
        echo "  $line"
    done
fi

echo ""
echo "💡 Tips:"
echo "  - View full file: cat <filename>"
echo "  - Search for security: grep '912828XJ8' <filename>"
echo "  - Count records: wc -l <filename>"
echo ""

