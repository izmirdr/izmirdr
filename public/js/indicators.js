// Technical Indicators Library
const Indicators = {

  // Simple Moving Average
  sma(data, period) {
    const result = [];
    for (let i = 0; i < data.length; i++) {
      if (i < period - 1) {
        result.push(null);
        continue;
      }
      let sum = 0;
      for (let j = i - period + 1; j <= i; j++) {
        sum += data[j].close;
      }
      result.push(sum / period);
    }
    return result;
  },

  // Exponential Moving Average
  ema(data, period) {
    const result = [];
    const multiplier = 2 / (period + 1);
    let prevEma = null;

    for (let i = 0; i < data.length; i++) {
      if (i < period - 1) {
        result.push(null);
        continue;
      }
      if (i === period - 1) {
        let sum = 0;
        for (let j = 0; j < period; j++) {
          sum += data[j].close;
        }
        prevEma = sum / period;
        result.push(prevEma);
        continue;
      }
      prevEma = (data[i].close - prevEma) * multiplier + prevEma;
      result.push(prevEma);
    }
    return result;
  },

  // RSI - Relative Strength Index
  rsi(data, period) {
    const result = [];
    const gains = [];
    const losses = [];

    for (let i = 0; i < data.length; i++) {
      if (i === 0) {
        result.push(null);
        gains.push(0);
        losses.push(0);
        continue;
      }

      const change = data[i].close - data[i - 1].close;
      gains.push(change > 0 ? change : 0);
      losses.push(change < 0 ? -change : 0);

      if (i < period) {
        result.push(null);
        continue;
      }

      if (i === period) {
        let avgGain = 0, avgLoss = 0;
        for (let j = 1; j <= period; j++) {
          avgGain += gains[j];
          avgLoss += losses[j];
        }
        avgGain /= period;
        avgLoss /= period;

        if (avgLoss === 0) {
          result.push(100);
        } else {
          const rs = avgGain / avgLoss;
          result.push(100 - (100 / (1 + rs)));
        }
        continue;
      }

      // Use smoothed RSI
      const prevRsi = result[i - 1];
      if (prevRsi === null) {
        result.push(null);
        continue;
      }

      // Re-calculate using running average
      let avgGain = 0, avgLoss = 0;
      const start = Math.max(1, i - period + 1);
      for (let j = start; j <= i; j++) {
        avgGain += gains[j];
        avgLoss += losses[j];
      }
      avgGain /= period;
      avgLoss /= period;

      if (avgLoss === 0) {
        result.push(100);
      } else {
        const rs = avgGain / avgLoss;
        result.push(100 - (100 / (1 + rs)));
      }
    }
    return result;
  },

  // MACD
  macd(data, fastPeriod = 12, slowPeriod = 26, signalPeriod = 9) {
    const fastEma = this.ema(data, fastPeriod);
    const slowEma = this.ema(data, slowPeriod);

    const macdLine = [];
    const macdData = [];

    for (let i = 0; i < data.length; i++) {
      if (fastEma[i] === null || slowEma[i] === null) {
        macdLine.push(null);
        macdData.push({ close: 0 });
      } else {
        const val = fastEma[i] - slowEma[i];
        macdLine.push(val);
        macdData.push({ close: val });
      }
    }

    // Signal line (EMA of MACD)
    const signalLine = [];
    const multiplier = 2 / (signalPeriod + 1);
    let prevSignal = null;
    let count = 0;

    for (let i = 0; i < macdLine.length; i++) {
      if (macdLine[i] === null) {
        signalLine.push(null);
        continue;
      }
      count++;
      if (count < signalPeriod) {
        signalLine.push(null);
        continue;
      }
      if (count === signalPeriod) {
        let sum = 0;
        let c = 0;
        for (let j = 0; j <= i; j++) {
          if (macdLine[j] !== null) {
            sum += macdLine[j];
            c++;
            if (c >= signalPeriod) break;
          }
        }
        prevSignal = sum / signalPeriod;
        signalLine.push(prevSignal);
        continue;
      }
      prevSignal = (macdLine[i] - prevSignal) * multiplier + prevSignal;
      signalLine.push(prevSignal);
    }

    // Histogram
    const histogram = [];
    for (let i = 0; i < macdLine.length; i++) {
      if (macdLine[i] === null || signalLine[i] === null) {
        histogram.push(null);
      } else {
        histogram.push(macdLine[i] - signalLine[i]);
      }
    }

    return { macdLine, signalLine, histogram };
  },

  // Bollinger Bands
  bollinger(data, period, stdDev = 2) {
    const smaValues = this.sma(data, period);
    const upper = [];
    const lower = [];
    const middle = smaValues;

    for (let i = 0; i < data.length; i++) {
      if (smaValues[i] === null) {
        upper.push(null);
        lower.push(null);
        continue;
      }

      let sumSq = 0;
      for (let j = i - period + 1; j <= i; j++) {
        sumSq += Math.pow(data[j].close - smaValues[i], 2);
      }
      const std = Math.sqrt(sumSq / period);
      upper.push(smaValues[i] + stdDev * std);
      lower.push(smaValues[i] - stdDev * std);
    }

    return { upper, middle, lower };
  },

  // Stochastic Oscillator
  stochastic(data, period, smoothK = 3, smoothD = 3) {
    const kValues = [];
    const dValues = [];

    for (let i = 0; i < data.length; i++) {
      if (i < period - 1) {
        kValues.push(null);
        continue;
      }

      let highest = -Infinity;
      let lowest = Infinity;
      for (let j = i - period + 1; j <= i; j++) {
        if (data[j].high > highest) highest = data[j].high;
        if (data[j].low < lowest) lowest = data[j].low;
      }

      const range = highest - lowest;
      const k = range === 0 ? 50 : ((data[i].close - lowest) / range) * 100;
      kValues.push(k);
    }

    // Smooth %K
    const smoothedK = [];
    for (let i = 0; i < kValues.length; i++) {
      if (kValues[i] === null || i < period - 1 + smoothK - 1) {
        smoothedK.push(null);
        continue;
      }
      let sum = 0;
      let count = 0;
      for (let j = i - smoothK + 1; j <= i; j++) {
        if (kValues[j] !== null) {
          sum += kValues[j];
          count++;
        }
      }
      smoothedK.push(count > 0 ? sum / count : null);
    }

    // %D (SMA of smoothed %K)
    for (let i = 0; i < smoothedK.length; i++) {
      if (smoothedK[i] === null) {
        dValues.push(null);
        continue;
      }
      let sum = 0;
      let count = 0;
      for (let j = Math.max(0, i - smoothD + 1); j <= i; j++) {
        if (smoothedK[j] !== null) {
          sum += smoothedK[j];
          count++;
        }
      }
      dValues.push(count >= smoothD ? sum / count : null);
    }

    return { k: smoothedK, d: dValues };
  },

  // ATR - Average True Range
  atr(data, period) {
    const result = [];
    const trValues = [];

    for (let i = 0; i < data.length; i++) {
      if (i === 0) {
        trValues.push(data[i].high - data[i].low);
        result.push(null);
        continue;
      }

      const tr = Math.max(
        data[i].high - data[i].low,
        Math.abs(data[i].high - data[i - 1].close),
        Math.abs(data[i].low - data[i - 1].close)
      );
      trValues.push(tr);

      if (i < period) {
        result.push(null);
        continue;
      }

      if (i === period) {
        let sum = 0;
        for (let j = 1; j <= period; j++) {
          sum += trValues[j];
        }
        result.push(sum / period);
        continue;
      }

      const prevAtr = result[i - 1];
      result.push(((prevAtr * (period - 1)) + tr) / period);
    }
    return result;
  },

  // VWAP
  vwap(data) {
    const result = [];
    let cumVolumePrice = 0;
    let cumVolume = 0;

    for (let i = 0; i < data.length; i++) {
      const typicalPrice = (data[i].high + data[i].low + data[i].close) / 3;
      cumVolumePrice += typicalPrice * data[i].volume;
      cumVolume += data[i].volume;

      result.push(cumVolume > 0 ? cumVolumePrice / cumVolume : typicalPrice);
    }
    return result;
  },

  // Volume Profile
  volumeProfile(data, numBins = 30) {
    if (data.length === 0) return [];

    let minPrice = Infinity;
    let maxPrice = -Infinity;
    for (const bar of data) {
      if (bar.low < minPrice) minPrice = bar.low;
      if (bar.high > maxPrice) maxPrice = bar.high;
    }

    const range = maxPrice - minPrice;
    if (range === 0) return [];

    const binSize = range / numBins;
    const bins = Array(numBins).fill(0).map((_, i) => ({
      price: minPrice + (i + 0.5) * binSize,
      priceMin: minPrice + i * binSize,
      priceMax: minPrice + (i + 1) * binSize,
      volume: 0,
      buyVolume: 0,
      sellVolume: 0
    }));

    for (const bar of data) {
      const midPrice = (bar.high + bar.low) / 2;
      for (const bin of bins) {
        if (midPrice >= bin.priceMin && midPrice < bin.priceMax) {
          bin.volume += bar.volume;
          if (bar.close >= bar.open) {
            bin.buyVolume += bar.volume;
          } else {
            bin.sellVolume += bar.volume;
          }
          break;
        }
      }
    }

    const maxVol = Math.max(...bins.map(b => b.volume));
    bins.forEach(b => { b.percent = maxVol > 0 ? b.volume / maxVol : 0; });

    return bins;
  }
};
