// starters.js - the templates that come with the printer. They are ordinary
// designs: every one was laid out with the designer's own elements, and each
// can be edited, copied or deleted like a template you made ("Bring back the
// starters" returns deleted ones). THEMES are the looks the designer offers.
(() => {
  'use strict';
  const T = (s, x, y, w, z, o) => Object.assign({ t: 'text', s, x, y, w, z, al: 'center' }, o);
  const S = (s, x, y, w, o) => Object.assign({ t: 'sym', s, x, y, w, h: w }, o);
  const ask = (k, o) => Object.assign({ k }, o);
  const B = (s, t, z, g, i, sym) => ({ s, t, z, g, i, sym: sym || 'star' });
  const P = (p, z, d, sym) => ({ p, z, d, sym: sym || 'star', halo: 1 });

  const THEMES = {
    movie:  { n: 'Movie', pic: 'ink',      corner: 'square', cr: 28, border: B('film', 3, 32, 8, 0), bg: P('none', 28, 3), head: 'narrow', body: 'clear', syms: ['popcorn', 'clapper-board', 'ticket', 'movie-camera', 'film-frames', 'star'] },
    circus: { n: 'Circus', pic: 'dots',     corner: 'scallop', cr: 40, border: B('bulbs', 3, 22, 8, 4), bg: P('rays', 26, 1), head: 'western', body: 'clear', syms: ['circus-tent', 'elephant', 'clown-face', 'ferris-wheel', 'lion', 'balloon'] },
    kinky:  { n: 'Kinky', pic: 'sketch',      corner: 'round', cr: 36, border: B('lace', 3, 30, 8, 6), bg: P('none', 28, 3), head: 'script', body: 'clear', syms: ['feather', 'locked', 'smiling-face-with-horns', 'chains', 'kiss-mark', 'peach'] },
    pizza:  { n: 'Pizza', pic: 'comic',      corner: 'square', cr: 28, border: B('check', 3, 28, 8, 0), bg: P('none', 28, 3), head: 'comic', body: 'clear', syms: ['pizza', 'cheese-wedge', 'tomato', 'mushroom', 'hot-pepper', 'fire'] },
    two:    { n: '2 for 1', pic: 'ink',    corner: 'ticket', cr: 26, border: B('dash', 5, 24, 12, 8), bg: P('none', 28, 3), head: 'narrow', body: 'clear', syms: ['ticket', 'star', 'sparkles', 'coin', 'wrapped-gift', 'bolt'] },
    date:   { n: 'Date night', pic: 'clean', corner: 'scallop', cr: 34, border: B('double', 3, 24, 6, 8), bg: P('none', 60, 2, 'heart-suit'), head: 'script', body: 'serif', syms: ['wine-glass', 'rose', 'candle', 'crescent-moon', 'heart-suit', 'clinking-glasses'] },
    iou:    { n: 'I O U', pic: 'lines',      corner: 'square', cr: 28, border: B('wave', 4, 26, 8, 8), bg: P('none', 28, 3), head: 'western', body: 'mono', syms: ['handshake', 'pencil', 'coin', 'hot-beverage', 'crown', 'key'] }
  };
  const doc = (name, th, h, els, o) => { const t = THEMES[th] || { corner: 'square', cr: 28, border: B('none', 4, 24, 10, 8), bg: P('none', 28, 3) };
    return Object.assign({ v: 1, th, name, w: 576, h, shape: 'rect', corner: t.corner, cr: t.cr, border: Object.assign({}, t.border), bg: Object.assign({}, t.bg), els }, o); };
  const TO = (x, y, w, z, o) => T('', x, y, w, z || 28, Object.assign({ al: 'left', pre: 'To:', k: 'To', b: 1 }, o));
  const FROM = (x, y, w, z, o) => T('', x, y, w, z || 28, Object.assign({ al: 'left', pre: 'From:', k: 'From', b: 1 }, o));
  const EXP = (x, y, w, z, o) => T('+90', x, y, w, z || 22, Object.assign({ al: 'left', pre: 'Expires', k: 'Expiry date', ft: 'date', e: 'hide' }, o));
  const NO = (v, x, y, w, z, o) => T(v, x, y, w, z || 22, Object.assign({ al: 'right', pre: 'No.', k: 'Coupon number', ft: 'num', e: 'hide' }, o));

  const LIST = {
    'coupon-movie': doc('Coupon: Movie', 'movie', 392, [
      T('ADMIT TWO', 56, 48, 310, 74, { f: 'narrow', fit: 1, al: 'left' }),
      T('Movie night of your choice', 56, 138, 310, 28, { b: 1, al: 'left', k: 'Good for', ft: 'long' }),
      TO(56, 218, 296), FROM(56, 260, 296), EXP(56, 316, 196, 19), NO('0001', 256, 316, 96, 19),
      { t: 'tear', x: 384, y: 0, w: 192, h: 392, st: 'dash', th: 3, sc: 0, nt: 1 },
      S('popcorn', 414, 52, 104), T('POPCORN', 402, 166, 128, 34, { f: 'narrow' }), T('One large, to share', 402, 208, 128, 20, { k: 'Stub: free extra', ft: 'long' }),
      S('clapper-board', 434, 278, 64) ]),
    'coupon-circus': doc('Coupon: Circus', 'circus', 432, [
      T('The Greatest Coupon', 76, 34, 424, 44, { f: 'western', cv: 22 }),
      S('elephant', 58, 160, 104), S('clown-face', 414, 160, 104),
      T('ON EARTH', 168, 132, 240, 52, { f: 'western', fit: 1 }),
      T('Roll up! Good for one day of fun and fairy floss', 172, 204, 232, 26, { b: 1, k: 'Good for', ft: 'long' }),
      TO(76, 314, 206, 26), FROM(300, 314, 200, 26), EXP(76, 364, 220, 20), NO('0001', 330, 364, 170, 20) ]),
    'coupon-kinky': doc('Coupon: Kinky', 'kinky', 420, [
      T('Naughty Coupon', 84, 56, 408, 62, { f: 'script', fit: 1 }),
      S('feather', 62, 148, 90, { r: -14 }), S('kiss-mark', 428, 150, 88, { r: 12 }),
      T('Good for one night of doing exactly as you\u2019re told', 160, 146, 256, 28, { b: 1, k: 'Good for', ft: 'long' }),
      TO(68, 266, 212, 26), FROM(300, 266, 212, 26),
      T('I\u2019m on top\nYou\u2019re on top', 68, 312, 212, 22, { al: 'left', tick: 1, k: 'Tick boxes', ft: 'long' }),
      EXP(300, 312, 212, 20, { al: 'right' }),
      T('Both must want to. Safe word: pineapple.', 300, 340, 212, 17, { al: 'right', k: 'Small print', ft: 'long' }) ]),
    'coupon-pizza': doc('Coupon: Pizza', 'pizza', 412, [
      S('pizza', 48, 48, 150, { r: -10 }), T('FREE PIZZA!', 208, 46, 322, 84, { f: 'comic', fit: 1 }),
      T('One pizza, any toppings, delivered to the couch', 212, 140, 314, 24, { b: 1, k: 'Good for', ft: 'long' }),
      T('Thin crust\nDeep pan\nExtra cheese', 52, 230, 190, 24, { al: 'left', tick: 1, k: 'Tick boxes', ft: 'long' }),
      TO(262, 230, 264, 26), FROM(262, 272, 264, 26), EXP(262, 326, 186, 18), NO('0001', 440, 326, 86, 18),
      S('tomato', 52, 324, 34), S('mushroom', 96, 324, 34), S('hot-pepper', 140, 324, 34) ]),
    'coupon-2for1': doc('Coupon: 2 for 1', 'two', 384, [
      T('2', 40, 32, 130, 200, { f: 'narrow', z: 200 }), T('FOR', 158, 96, 90, 46, { f: 'narrow', lb: 'black' }), T('1', 244, 32, 110, 200, { f: 'narrow' }),
      T('on hugs, coffees or favours', 44, 252, 330, 28, { b: 1, k: 'On what', ft: 'long' }),
      EXP(44, 326, 200, 20), NO('0001', 240, 326, 134, 20),
      { t: 'tear', x: 396, y: 0, w: 180, h: 192, st: 'dash', th: 3, sc: 0, nt: 1 }, { t: 'tear', x: 396, y: 192, w: 180, h: 192, st: 'dash', th: 3, sc: 0, nt: 1 },
      T('FIRST\nONE', 410, 48, 142, 42, { f: 'narrow' }), T('Used', 440, 154, 90, 20, { al: 'left', tick: 1 }),
      T('SECOND\nONE', 410, 212, 142, 42, { f: 'narrow' }), T('Used', 440, 322, 90, 20, { al: 'left', tick: 1 }) ], { corner: 'square' }),
    'coupon-date': doc('Coupon: Date night', 'date', 460, [
      T('Date Night', 96, 36, 384, 84, { f: 'script', fit: 1 }), { t: 'line', x: 168, y: 134, w: 240, h: 20, st: 'sym', th: 3, zz: 18, g: 14, sym: 'heart-suit' },
      T('Dinner, a walk and no phones', 136, 172, 304, 30, { f: 'serif', it: 1, b: 1, k: 'Good for', ft: 'long' }),
      S('wine-glass', 52, 158, 74), S('rose', 450, 158, 74),
      T('', 68, 262, 300, 26, { f: 'serif', b: 1, al: 'left', pre: 'For', k: 'To' }), T('', 68, 304, 300, 26, { f: 'serif', b: 1, al: 'left', pre: 'With love,', k: 'From' }),
      T('', 68, 346, 300, 26, { f: 'serif', b: 1, al: 'left', pre: 'When', k: 'When' }),
      S('candle', 410, 256, 112), T('Babysitter booked', 68, 396, 300, 22, { f: 'serif', al: 'left', tick: 1, k: 'Tick boxes', ft: 'long' }) ]),
    'coupon-iou': doc('Coupon: I O U', 'iou', 420, [
      T('I O U', 60, 40, 456, 110, { f: 'western', fit: 1 }),
      T('One big favour, no questions asked', 64, 168, 448, 28, { f: 'mono', b: 1, k: 'What is owed', ft: 'long' }),
      { t: 'write', x: 64, y: 226, w: 448, h: 44, n: 1, th: 2 },
      TO(64, 288, 216, 24, { f: 'mono' }), FROM(296, 288, 216, 24, { f: 'mono' }),
      EXP(64, 342, 320, 18, { f: 'mono', pre: 'Call it in by' }), T('Repaid', 392, 338, 120, 22, { f: 'mono', b: 1, al: 'left', tick: 1 }) ]),
    'reminder': doc('Reminder', '', 260, [
      T('Bins out tonight', 24, 24, 528, 76, { f: 'narrow', k: 'Big line', ft: 'long' }),
      { t: 'line', x: 24, y: 124, w: 528, h: 12, st: 'solid', th: 4 },
      T('Green bin and recycling', 24, 150, 528, 32, { k: 'Small line', ft: 'long', e: 'hide' }) ], { auto: 1 }),
    'recipe': doc('Recipe', '', 700, [
      T('Pancakes', 24, 20, 420, 64, { f: 'script', al: 'left', k: 'Title' }), S('cooking', 462, 14, 88),
      T('Serves 4, 20 minutes', 24, 100, 420, 24, { al: 'left', k: 'Details', e: 'hide' }),
      { t: 'line', x: 24, y: 136, w: 528, h: 12, st: 'solid', th: 3 },
      T('2 cups flour\n2 eggs\n1\u00bd cups milk\nPinch of salt', 24, 162, 528, 30, { al: 'left', tick: 1, k: 'Ingredients', ft: 'long' }),
      { t: 'line', x: 24, y: 320, w: 528, h: 12, st: 'dash', th: 3 },
      T('1. Whisk everything until smooth.\n2. Rest for 10 minutes.\n3. Fry until golden on both sides.', 24, 346, 528, 28, { al: 'left', k: 'Method', ft: 'long' }) ], { auto: 1 }),
    'photostrip': doc('Photo strip', '', 1180, [
      { t: 'pic', x: 48, y: 24, w: 480, h: 340, m: 'photo', k: 'Photo 1' }, { t: 'pic', x: 48, y: 380, w: 480, h: 340, m: 'photo', k: 'Photo 2' }, { t: 'pic', x: 48, y: 736, w: 480, h: 340, m: 'photo', k: 'Photo 3' },
      T('Good times', 48, 1092, 480, 52, { f: 'script', k: 'Caption', e: 'hide' }), T('{date}', 48, 1160, 480, 24, {}) ], { auto: 1 })
  };
  for (const k in LIST) LIST[k].els.forEach((e, i) => { e.i = i + 1; });
  window.DZ_THEMES = THEMES; window.DZ_STARTERS = LIST;
})();
