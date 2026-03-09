const express = require('express');
const http = require('http');
const WebSocket = require('ws');
const path = require('path');
const { MarketDataEngine } = require('./marketData');

const app = express();
const server = http.createServer(app);
const wss = new WebSocket.Server({ server });

const PORT = process.env.PORT || 3000;

// Serve static files
app.use(express.static(path.join(__dirname, '..', 'public')));
app.use(express.json());

// Market data engine
const marketEngine = new MarketDataEngine();

// REST API for historical data
app.get('/api/history/:symbol', (req, res) => {
  const { symbol } = req.params;
  const timeframe = req.query.timeframe || '5m';
  const bars = parseInt(req.query.bars) || 500;
  const data = marketEngine.getHistoricalData(symbol, timeframe, bars);
  res.json(data);
});

app.get('/api/symbols', (req, res) => {
  res.json(marketEngine.getSymbols());
});

app.get('/api/orderbook/:symbol', (req, res) => {
  const { symbol } = req.params;
  res.json(marketEngine.getOrderBook(symbol));
});

// WebSocket for real-time data
wss.on('connection', (ws) => {
  let subscribedSymbols = new Set();
  let intervalId = null;

  ws.on('message', (message) => {
    try {
      const msg = JSON.parse(message);
      if (msg.type === 'subscribe') {
        subscribedSymbols.add(msg.symbol);
      } else if (msg.type === 'unsubscribe') {
        subscribedSymbols.delete(msg.symbol);
      } else if (msg.type === 'placeOrder') {
        const result = marketEngine.placeOrder(msg.order);
        ws.send(JSON.stringify({ type: 'orderResult', data: result }));
      }
    } catch (e) {
      // ignore malformed messages
    }
  });

  // Send real-time ticks
  intervalId = setInterval(() => {
    subscribedSymbols.forEach(symbol => {
      const tick = marketEngine.generateTick(symbol);
      if (tick) {
        ws.send(JSON.stringify({ type: 'tick', symbol, data: tick }));
      }
      const ob = marketEngine.getOrderBook(symbol);
      ws.send(JSON.stringify({ type: 'orderbook', symbol, data: ob }));
    });
  }, 250);

  ws.on('close', () => {
    if (intervalId) clearInterval(intervalId);
  });
});

server.listen(PORT, () => {
  console.log(`Sierra Chart Clone running on http://localhost:${PORT}`);
});
