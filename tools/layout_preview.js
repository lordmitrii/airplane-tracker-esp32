// Mirrors flight_screen.cpp and led_panel.cpp. Change them together.
const SCALE = 8;
const OFF = "#141519";
const PADDING = 1;
const WHITE = 0xFFFFFF;
const SECONDARY = 0x00B4FF;
const ACCENT = 0xFDE100;
const LEVEL = 0x808080;
const LEVEL_ICON = [0x00, 0x00, 0xF8, 0x00, 0x00];

let panel = null;
let shown = { layout: {}, flight: {} };

function pixel(context, x, y, rgb) {
  if (x < 0 || y < 0 || x >= 64 || y >= 32) return;
  context.fillStyle = rgb ? "#" + rgb.toString(16).padStart(6, "0") : OFF;
  context.fillRect(x * SCALE + 1, y * SCALE + 1, SCALE - 1, SCALE - 1);
}

function fill(context, x, y, width, height, rgb) {
  for (let row = 0; row < height; ++row)
    for (let column = 0; column < width; ++column) pixel(context, x + column, y + row, rgb);
}

function textWidth(text, small) {
  return text ? text.length * (small ? 4 : 6) - 1 : 0;
}

function drawText(context, text, small, x, y, rgb) {
  for (const character of text) {
    const code = character.charCodeAt(0);
    if (small) {
      const glyph = panel.smallFont.glyphs[code - 0x20];
      if (!glyph) continue;
      const [offset, width, height, advance, xOffset, yOffset] = glyph;
      for (let bit = 0; bit < width * height; ++bit) {
        if (panel.smallFont.bitmap[offset + (bit >> 3)] & (0x80 >> (bit & 7)))
          pixel(context, x + xOffset + bit % width, y + 5 + yOffset + Math.floor(bit / width), rgb);
      }
      x += advance;
    } else {
      for (let column = 0; column < 5; ++column)
        for (let row = 0; row < 8; ++row)
          if (panel.font[code * 5 + column] & (1 << row)) pixel(context, x + column, y + row, rgb);
      x += 6;
    }
  }
}

function airlineFor(callsign) {
  if (!/^[A-Za-z]{3}[0-9]/.test(callsign)) return { name: "Private", code: "PVT", background: 0x404040, foreground: WHITE };
  const prefix = callsign.slice(0, 3);
  return panel.airlines[prefix] || { name: "", code: prefix, background: 0x404040, foreground: WHITE };
}

function scrollOffset(line, elapsed) {
  const overflow = textWidth(line.text, line.small) - (64 - PADDING - line.x);
  if (overflow <= 0) return 0;
  const travel = overflow * 70;
  const time = elapsed % (travel + 3000);
  if (time < 1500) return 0;
  return time >= 1500 + travel ? overflow : Math.floor((time - 1500) / 70);
}

function draw(now) {
  requestAnimationFrame(draw);
  const canvas = document.getElementById("preview");
  const context = canvas.getContext("2d");
  context.fillStyle = "#000";
  context.fillRect(0, 0, canvas.width, canvas.height);
  fill(context, 0, 0, 64, 32, 0);
  if (!panel || !("logoX" in shown.layout)) return;

  const { layout, flight } = shown;
  const clean = value => value.replace(/[^A-Za-z0-9-]/g, "").slice(0, 10);
  const callsign = clean(flight.callsign) || "UNKNOWN";
  const from = clean(flight.from);
  const to = clean(flight.to);
  const journey = from && to ? from + ">" + to : callsign;
  const airline = airlineFor(clean(flight.callsign));
  const type = clean(flight.type);

  const route = { text: journey, small: !layout.routeFont, x: layout.routeX, y: layout.routeY, rgb: ACCENT };
  const small = !layout.altitudeFont;
  const feet = String(parseInt(clean(flight.alt), 10) || 0);
  let altitude = feet + "ft";
  const lines = [
    { text: airline.name || callsign, small: !layout.airlineFont, x: layout.airlineX, y: layout.airlineY, rgb: WHITE },
    { text: panel.types[type] || type, small: !layout.modelFont, x: layout.modelX, y: layout.modelY, rgb: SECONDARY },
    route,
  ];
  const height = isSmall => isSmall ? 5 : 8;
  const sharing = lines.filter(line => line.y < layout.altitudeY + height(small) && layout.altitudeY < line.y + height(line.small));
  const taken = Math.max(0, ...sharing.map(line => line.x + textWidth(line.text, line.small) + PADDING + 5 + 1));
  if (taken + textWidth(altitude, small) > layout.altitudeRight) altitude = feet;
  const altitudeX = layout.altitudeRight - textWidth(altitude, small);
  lines.push({ text: altitude, small, x: altitudeX, y: layout.altitudeY, rgb: WHITE });
  for (const line of lines) drawText(context, line.text, line.small, line.x - scrollOffset(line, now), line.y, line.rgb);

  const size = layout.logoSize;
  fill(context, layout.logoX - PADDING, layout.logoY - PADDING, size + 2 * PADDING, size + 2 * PADDING, 0);
  const logo = panel.logos[airline.code];
  if (logo) {
    for (let y = 0; y < size; ++y)
      for (let x = 0; x < size; ++x) {
        const value = logo[Math.floor(y * 16 / size) * 16 + Math.floor(x * 16 / size)];
        const rgb = (((value >> 11) * 255 / 31) << 16) | ((((value >> 5) & 63) * 255 / 63) << 8) | ((value & 31) * 255 / 31);
        pixel(context, layout.logoX + x, layout.logoY + y, rgb);
      }
  } else {
    fill(context, layout.logoX, layout.logoY, size, size, airline.background);
    const tiny = textWidth(airline.code, false) >= size;
    drawText(context, airline.code, tiny, layout.logoX + Math.trunc((size - textWidth(airline.code, tiny)) / 2),
             layout.logoY + Math.trunc((size - (tiny ? 5 : 7)) / 2), airline.foreground);
  }

  LEVEL_ICON.forEach((bits, row) => {
    for (let column = 0; column < 5; ++column)
      if (bits & (0x80 >> column)) pixel(context, altitudeX - 6 + column, layout.altitudeY + row, LEVEL);
  });
}

async function loadPreview() {
  const response = await fetch("/panel");
  if (response.ok) panel = await response.json();
  else document.getElementById("status").textContent = "Preview unavailable. Run just build once, then reload.";
}

loadPreview();
requestAnimationFrame(draw);
