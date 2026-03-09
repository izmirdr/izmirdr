class MarketDataEngine {
  constructor() {
    this.symbols = {
      'ES': { name: 'E-mini S&P 500', basePrice: 5250.00, tickSize: 0.25, pointValue: 50, volatility: 0.0008 },
      'NQ': { name: 'E-mini NASDAQ 100', basePrice: 18500.00, tickSize: 0.25, pointValue: 20, volatility: 0.0012 },
      'CL': { name: 'Crude Oil', basePrice: 78.50, tickSize: 0.01, pointValue: 1000, volatility: 0.001 },
      'GC': { name: 'Gold', basePrice: 2050.00, tickSize: 0.10, pointValue: 100, volatility: 0.0006 },
      'EURUSD': { name: 'EUR/USD', basePrice: 1.0850, tickSize: 0.00001, pointValue: 100000, volatility: 0.0003 },
      'GBPUSD': { name: 'GBP/USD', basePrice: 1.2650, tickSize: 0.00001, pointValue: 100000, volatility: 0.0004 },
      'BTC': { name: 'Bitcoin', basePrice: 65000.00, tickSize: 0.01, pointValue: 1, volatility: 0.002 },
      'YM': { name: 'E-mini Dow', basePrice: 39200.00, tickSize: 1.00, pointValue: 5, volatility: 0.0007 },
      'RTY': { name: 'E-mini Russell 2000', basePrice: 2050.00, tickSize: 0.10, pointValue: 50, volatility: 0.001 },
      '6E': { name: 'Euro FX Futures', basePrice: 1.0850, tickSize: 0.00005, pointValue: 125000, volatility: 0.0003 },
    };

    this.currentPrices = {};
    this.historicalCache = {};
    this.orders = [];
    this.positions = [];
    this.orderIdCounter = 1;

    // Initialize current prices
    for (const [sym, info] of Object.entries(this.symbols)) {
      this.currentPrices[sym] = info.basePrice;
    }
  }

  getSymbols() {
    return Object.entries(this.symbols).map(([symbol, info]) => ({
      symbol,
      name: info.name,
      price: this.currentPrices[symbol],
      tickSize: info.tickSize,
      pointValue: info.pointValue
    }));
  }

  getHistoricalData(symbol, timeframe, bars) {
    const info = this.symbols[symbol];
    if (!info) return [];

    const cacheKey = `${symbol}_${timeframe}_${bars}`;
    if (this.historicalCache[cacheKey]) {
      return this.historicalCache[cacheKey];
    }

    const tfMinutes = this._timeframeToMinutes(timeframe);
    const data = [];
    let price = info.basePrice * (1 - info.volatility * 50);
    const now = Date.now();
    const msPerBar = tfMinutes * 60 * 1000;

    // Generate realistic OHLCV data with trends
    let trend = 0;
    let trendStrength = 0;
    let trendDuration = 0;

    for (let i = bars; i >= 0; i--) {
      // Simulate trend changes
      trendDuration--;
      if (trendDuration <= 0) {
        trend = (Math.random() - 0.48) * 2; // slight bullish bias
        trendStrength = Math.random() * 0.5 + 0.3;
        trendDuration = Math.floor(Math.random() * 30) + 10;
      }

      const vol = info.volatility * (0.5 + Math.random() * 1.5);
      const drift = trend * trendStrength * vol;

      const open = price;
      const range = price * vol;

      // Generate intra-bar price action
      let high = open;
      let low = open;
      let close = open;

      const steps = 20;
      let p = open;
      for (let s = 0; s < steps; s++) {
        const change = p * vol * (Math.random() - 0.5 + drift) / Math.sqrt(steps);
        p += change;
        if (p > high) high = p;
        if (p < low) low = p;
      }
      close = p;

      // Ensure OHLC consistency
      high = Math.max(open, close, high);
      low = Math.min(open, close, low);

      // Volume simulation with realistic patterns
      const baseVol = 1000 + Math.random() * 5000;
      const volSpike = Math.random() > 0.9 ? 3 + Math.random() * 5 : 1;
      const volume = Math.floor(baseVol * volSpike);

      const timestamp = now - (i * msPerBar);

      data.push({
        time: timestamp,
        open: this._roundToTick(open, info.tickSize),
        high: this._roundToTick(high, info.tickSize),
        low: this._roundToTick(low, info.tickSize),
        close: this._roundToTick(close, info.tickSize),
        volume
      });

      price = close;
    }

    this.currentPrices[symbol] = data[data.length - 1].close;
    this.historicalCache[cacheKey] = data;
    return data;
  }

  generateTick(symbol) {
    const info = this.symbols[symbol];
    if (!info) return null;

    const price = this.currentPrices[symbol];
    const change = price * info.volatility * (Math.random() - 0.5) * 0.3;
    const newPrice = this._roundToTick(price + change, info.tickSize);
    this.currentPrices[symbol] = newPrice;

    const volume = Math.floor(1 + Math.random() * 50);

    return {
      time: Date.now(),
      price: newPrice,
      volume,
      bid: this._roundToTick(newPrice - info.tickSize, info.tickSize),
      ask: this._roundToTick(newPrice + info.tickSize, info.tickSize),
      change: newPrice - info.basePrice,
      changePercent: ((newPrice - info.basePrice) / info.basePrice * 100)
    };
  }

  getOrderBook(symbol) {
    const info = this.symbols[symbol];
    if (!info) return { bids: [], asks: [] };

    const price = this.currentPrices[symbol];
    const bids = [];
    const asks = [];
    const levels = 15;

    for (let i = 0; i < levels; i++) {
      const bidPrice = this._roundToTick(price - (i + 1) * info.tickSize * (1 + Math.random()), info.tickSize);
      const askPrice = this._roundToTick(price + (i + 1) * info.tickSize * (1 + Math.random()), info.tickSize);
      const bidSize = Math.floor(5 + Math.random() * 200 / (i + 1));
      const askSize = Math.floor(5 + Math.random() * 200 / (i + 1));

      bids.push({ price: bidPrice, size: bidSize });
      asks.push({ price: askPrice, size: askSize });
    }

    return { bids, asks, lastPrice: price };
  }

  placeOrder(order) {
    const id = this.orderIdCounter++;
    const info = this.symbols[order.symbol];
    if (!info) return { success: false, error: 'Unknown symbol' };

    const filledPrice = this.currentPrices[order.symbol];
    const newOrder = {
      id,
      symbol: order.symbol,
      side: order.side,
      type: order.type || 'market',
      quantity: order.quantity || 1,
      price: order.type === 'limit' ? order.price : filledPrice,
      filledPrice: order.type === 'market' ? filledPrice : null,
      status: order.type === 'market' ? 'filled' : 'working',
      timestamp: Date.now()
    };

    this.orders.push(newOrder);

    if (newOrder.status === 'filled') {
      this._updatePosition(newOrder);
    }

    return { success: true, order: newOrder, positions: this.positions };
  }

  _updatePosition(order) {
    let pos = this.positions.find(p => p.symbol === order.symbol);
    if (!pos) {
      pos = { symbol: order.symbol, quantity: 0, avgPrice: 0, pnl: 0 };
      this.positions.push(pos);
    }

    const qty = order.side === 'buy' ? order.quantity : -order.quantity;
    if ((pos.quantity >= 0 && qty > 0) || (pos.quantity <= 0 && qty < 0)) {
      // Adding to position
      const totalCost = pos.avgPrice * Math.abs(pos.quantity) + order.filledPrice * Math.abs(qty);
      pos.quantity += qty;
      pos.avgPrice = pos.quantity !== 0 ? totalCost / Math.abs(pos.quantity) : 0;
    } else {
      // Reducing position
      const closedQty = Math.min(Math.abs(pos.quantity), Math.abs(qty));
      const pnlPerUnit = pos.quantity > 0
        ? order.filledPrice - pos.avgPrice
        : pos.avgPrice - order.filledPrice;
      pos.pnl += pnlPerUnit * closedQty;
      pos.quantity += qty;
      if (pos.quantity === 0) pos.avgPrice = 0;
    }
  }

  _roundToTick(price, tickSize) {
    return Math.round(price / tickSize) * tickSize;
  }

  _timeframeToMinutes(tf) {
    const map = {
      '1m': 1, '3m': 3, '5m': 5, '15m': 15, '30m': 30,
      '1h': 60, '4h': 240, '1d': 1440, '1w': 10080
    };
    return map[tf] || 5;
  }
}

module.exports = { MarketDataEngine };
