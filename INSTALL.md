# Number Bars Indicator for Sierra Chart

## Overview

This is a custom ACSIL (Advanced Custom Study Interface and Language) indicator for Sierra Chart that displays **Number Bars** (also known as Footprint Chart / Order Flow). It shows volume activity at each price level within every bar, providing detailed insight into buying and selling pressure.

## Included Studies

The file `NumberBars.cpp` contains **3 studies**:

### 1. Number Bars (Main)
Full-featured Number Bars indicator that displays:
- **Bid x Ask** volume at each price level
- **Delta** (Ask Volume - Bid Volume) per level
- **Total Volume** per level
- **Point of Control (POC)** - the price with highest volume
- **Cumulative Delta** displayed below each bar
- **Imbalance Detection** - highlights levels where one side dominates
- **High Volume Node** detection

### 2. Number Bars - Volume Histogram
Simplified version that draws colored horizontal bars at each price level, proportional to volume.

### 3. Number Bars - Delta Profile
Focused on delta analysis, showing:
- Delta value at each price level (color-coded green/red)
- Max/Min delta price levels as dots
- Cumulative delta below each bar

## Installation

### Step 1: Copy the Source File
Copy `NumberBars.cpp` to your Sierra Chart `ACS_Source` folder:
```
C:\SierraChart\ACS_Source\NumberBars.cpp
```

### Step 2: Compile
1. Open Sierra Chart
2. Go to **Analysis > Build Custom Studies DLL**
3. Select `NumberBars.cpp` from the list (or type the name)
4. Click **Build**
5. Wait for compilation to complete (check the message log for success)

### Step 3: Add to Chart
1. Open a chart with **tick-by-tick data** (required for accurate bid/ask separation)
2. Go to **Analysis > Studies on Chart**
3. Click **Add Custom Study**
4. Find one of:
   - `Number Bars`
   - `Number Bars - Volume Histogram`
   - `Number Bars - Delta Profile`
5. Click **Add** and then **OK**

## Configuration (Number Bars - Main Study)

| Setting | Description | Default |
|---------|-------------|---------|
| Display Mode | 0=Bid x Ask, 1=Delta, 2=Total Vol, 3=All | 0 |
| Positive Delta Color | Color for positive delta (more buying) | Green |
| Negative Delta Color | Color for negative delta (more selling) | Red |
| POC Highlight Color | Color for Point of Control level | Orange |
| Text Size | Font size in points | 10 |
| Show Delta Values | Display delta numbers | Yes |
| Show Bid x Ask | Display bid/ask split | Yes |
| Show Total Volume | Display total volume | Yes |
| Highlight Point of Control | Bold POC level | Yes |
| Highlight Imbalances | Detect and highlight imbalances | Yes |
| Imbalance Ratio | Ratio threshold for imbalance (e.g., 3.0 = 300%) | 3.0 |
| Show Cumulative Delta | Show CD below each bar | Yes |
| High Volume Node Threshold | Multiplier of average for HVN detection | 2.0 |
| Cell Background Color | Background color of cells | Dark Gray |
| Default Text Color | Default text color for neutral delta | Light Gray |
| POC Bar Width | Width percentage for POC marker | 80% |

## Requirements

- **Sierra Chart** (version 2400+)
- **Tick-by-tick or 1-tick data feed** for accurate bid/ask volume separation
- The chart must have **Volume at Price** data available (most real-time feeds support this)

## Data Requirements

For accurate Number Bars, your data feed must provide:
- Bid volume and Ask volume separately (not just total volume)
- Tick-by-tick data resolution

Supported data feeds:
- Denali Exchange Data Feed (recommended)
- CQG
- Rithmic
- Other feeds with bid/ask volume separation

## Notes

- The indicator uses `sc.MaintainVolumeAtPriceData = 1` to ensure volume-at-price data is maintained
- Drawing uses `s_UseTool` with `DRAWING_TEXT` for number display
- Each price level gets a unique line number to allow proper add/adjust behavior
- Performance may be affected on charts with many bars visible; consider limiting visible bars or using the simplified Volume Histogram version

## Troubleshooting

- **No numbers appearing**: Ensure your data feed provides bid/ask volume separation and tick data
- **Compilation errors**: Make sure `SierraChart.h` is in the include path (it should be automatic in the ACS_Source folder)
- **Performance issues**: Reduce the number of visible bars or switch to the Volume Histogram variant
- **Numbers overlapping**: Increase text size or zoom in on the chart
