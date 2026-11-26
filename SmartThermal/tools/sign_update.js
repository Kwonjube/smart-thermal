#!/usr/bin/env node
// sign_update.js - signed updates for SmartThermal Pro (v0.27.0-s3).
// Node 18 or later, nothing to install. Run from the repository folder.
//
//   node SmartThermal/tools/sign_update.js keygen
//       Once. Makes your private signing key in your home folder
//       (~/.smartthermal/update-signing-key.pem - keep it there and keep a
//       copy somewhere safe, e.g. a USB stick in a drawer) and writes the
//       matching PUBLIC key into SmartThermal/src/update/UpdateKey.h. Then compile and
//       flash by USB once: from then on that unit accepts only updates
//       signed with your key. Refuses to replace an existing key.
//
//   node SmartThermal/tools/sign_update.js sign <SmartThermalPro.ino.bin>
//       For each release. Takes the firmware from the Arduino IDE's
//       Sketch > Export Compiled Binary, reads the version from src/core/Config.h,
//       and writes, into dist/updates/pro/:
//         smartthermal-pro-<version>.stu   the signed update
//         latest.json                      what the printers check daily
//       Give both files to the website chat for
//       https://justifiedsystems.com.au/lab/smart-thermal/updates/pro/
//
//   node SmartThermal/tools/sign_update.js pubkey
//       Writes UpdateKey.h again from the private key you already have
//       (after replacing the SmartThermal folder with a new version, whose
//       UpdateKey.h is the empty placeholder). Makes no new key.
//
//   node SmartThermal/tools/sign_update.js verify <file.stu>
//       Checks a signed file against the key in UpdateKey.h.
//
// Options: --key <pem> (another key file), --version <v>, --out <dir>.
// File format: SmartThermal/src/update/UpdateCheck.h.
'use strict';
const fs = require('fs');
const os = require('os');
const path = require('path');
const crypto = require('crypto');

const ROOT = path.resolve(__dirname, '..');                 // SmartThermal/
// (STU_KEY_H: another header, for tests/host/update_test.sh only.)
const KEY_H = process.env.STU_KEY_H || path.join(ROOT, 'src', 'update', 'UpdateKey.h');
const DEF_KEY = path.join(os.homedir(), '.smartthermal', 'update-signing-key.pem');
const TARGET = 'esp32s3';

function arg(name, def) {
  const i = process.argv.indexOf('--' + name);
  return i > 0 && process.argv[i + 1] ? process.argv[i + 1] : def;
}
function die(msg) { console.error('sign_update: ' + msg); process.exit(1); }

function publicPoint(keyObj) {
  // Uncompressed P-256 point: 0x04 || X || Y, from the key's JWK.
  const j = keyObj.export({ format: 'jwk' });
  const b = s => Buffer.from(s.replace(/-/g, '+').replace(/_/g, '/'), 'base64');
  return Buffer.concat([Buffer.from([4]), b(j.x), b(j.y)]);
}

function keyFromHeader() {
  const s = fs.readFileSync(KEY_H, 'utf8');
  const m = s.match(/UPDATE_PUBKEY\[65\]\s*=\s*\{([^}]*)\}/);
  if (!m) die('UpdateKey.h: no UPDATE_PUBKEY found');
  return Buffer.from(m[1].split(',').map(x => x.trim()).filter(Boolean).map(x => parseInt(x, 16)));
}

function writeKeyHeader(pub) {
  const hex = Array.from(pub, b => '0x' + b.toString(16).padStart(2, '0'));
  const rows = [];
  for (let i = 0; i < hex.length; i += 12) rows.push('  ' + hex.slice(i, i + 12).join(', '));
  const id = crypto.createHash('sha256').update(pub).digest('hex').slice(0, 16);
  fs.writeFileSync(KEY_H,
`// UpdateKey.h - the PUBLIC half of the owner's update signing key
// (SmartThermal Pro, v0.27.0-s3). Written by tools/sign_update.js keygen.
// Public by design: it can only check signatures, never make them. The
// private half stays on the owner's PC and never goes in the repository.
// A unit accepts an update over Wi-Fi only if this key verifies it.
// Key id: ${id}
#pragma once
#include <stdint.h>
static const uint8_t UPDATE_PUBKEY[65] = {
${rows.join(',\n')}
};
`);
  return id;
}

function versionFromConfig() {
  const s = fs.readFileSync(path.join(ROOT, 'src', 'core', 'Config.h'), 'utf8');
  const m = s.match(/#define\s+FIRMWARE_VERSION\s+"([^"]+)"/);
  if (!m) die('Config.h: FIRMWARE_VERSION not found');
  return m[1];
}

function header(fw, version, privateKey) {
  if (Buffer.byteLength(version) > 16) die('version longer than 16 characters');
  const h = Buffer.alloc(132);
  h.write('STUPDT01', 0, 'ascii');
  h.write(version, 8, 'ascii');
  h.write(TARGET, 24, 'ascii');
  h.writeUInt32LE(fw.length, 32);
  crypto.createHash('sha256').update(fw).digest().copy(h, 36);
  const sig = crypto.sign('sha256', h.subarray(0, 68), { key: privateKey, dsaEncoding: 'ieee-p1363' });
  sig.copy(h, 68);
  return h;
}

function verify(file, pub) {
  const d = fs.readFileSync(file);
  if (d.length < 132 || d.toString('ascii', 0, 8) !== 'STUPDT01') return 'not a SmartThermal update file';
  const h = d.subarray(0, 132), fw = d.subarray(132);
  const key = crypto.createPublicKey({ key: { kty: 'EC', crv: 'P-256',
    x: pub.subarray(1, 33).toString('base64url'), y: pub.subarray(33).toString('base64url') }, format: 'jwk' });
  if (!crypto.verify('sha256', h.subarray(0, 68), { key, dsaEncoding: 'ieee-p1363' }, h.subarray(68, 132)))
    return 'signature does not match UpdateKey.h';
  if (h.readUInt32LE(32) !== fw.length) return 'length does not match';
  if (!crypto.createHash('sha256').update(fw).digest().equals(h.subarray(36, 68))) return 'firmware hash does not match';
  return null;
}

const cmd = process.argv[2];
if (cmd === 'keygen') {
  const keyFile = arg('key', DEF_KEY);
  if (fs.existsSync(keyFile)) die(keyFile + ' already exists. Not replaced: units already flashed trust it.');
  const { privateKey, publicKey } = crypto.generateKeyPairSync('ec', { namedCurve: 'prime256v1' });
  fs.mkdirSync(path.dirname(keyFile), { recursive: true });
  fs.writeFileSync(keyFile, privateKey.export({ type: 'pkcs8', format: 'pem' }), { mode: 0o600 });
  const id = writeKeyHeader(publicPoint(publicKey));
  console.log('Private key (keep it secret, keep a backup): ' + keyFile);
  console.log('Public key written to SmartThermal/src/update/UpdateKey.h (key id ' + id + ').');
  console.log('Next: node SmartThermal/tools/make_pro.js, then compile and flash SmartThermalPro by USB once.');
} else if (cmd === 'pubkey') {
  const keyFile = arg('key', DEF_KEY);
  if (!fs.existsSync(keyFile)) die('no signing key at ' + keyFile + ' (run keygen first)');
  const id = writeKeyHeader(publicPoint(crypto.createPublicKey(crypto.createPrivateKey(fs.readFileSync(keyFile)))));
  console.log('Public key written to SmartThermal/src/update/UpdateKey.h (key id ' + id + '), from ' + keyFile + '.');
  console.log('Next: node SmartThermal/tools/make_pro.js, then compile.');
} else if (cmd === 'sign') {
  const bin = process.argv[3];
  if (!bin || !fs.existsSync(bin)) die('usage: sign <SmartThermalPro.ino.bin>');
  const keyFile = arg('key', DEF_KEY);
  if (!fs.existsSync(keyFile)) die('no signing key at ' + keyFile + ' (run keygen first)');
  const privateKey = crypto.createPrivateKey(fs.readFileSync(keyFile));
  // The key must be the one built into the firmware, or units will refuse it.
  if (!publicPoint(crypto.createPublicKey(privateKey)).equals(keyFromHeader()))
    die('this key does not match SmartThermal/src/update/UpdateKey.h - units built from it would refuse the update');
  const fw = fs.readFileSync(bin);
  if (fw[0] !== 0xE9) die(bin + ' is not an ESP32 firmware image (use the .bin from Export Compiled Binary, not merged.bin)');
  const version = arg('version', versionFromConfig());
  const out = path.resolve(arg('out', path.join(ROOT, '..', 'dist', 'updates', 'pro')));
  fs.mkdirSync(out, { recursive: true });
  const name = 'smartthermal-pro-' + version + '.stu';
  const stu = Buffer.concat([header(fw, version, privateKey), fw]);
  fs.writeFileSync(path.join(out, name), stu);
  const latest = { product: 'smartthermal-pro', version, file: name, size: stu.length,
                   sha256: crypto.createHash('sha256').update(stu).digest('hex'),
                   date: new Date().toISOString().slice(0, 10) };
  fs.writeFileSync(path.join(out, 'latest.json'), JSON.stringify(latest, null, 2) + '\n');
  const bad = verify(path.join(out, name), keyFromHeader());
  if (bad) die('self-check failed: ' + bad);
  console.log('Signed ' + version + ': ' + path.join(out, name) + ' (' + stu.length + ' bytes)');
  console.log('and ' + path.join(out, 'latest.json') + '. Give both to the website chat.');
} else if (cmd === 'verify') {
  const f = process.argv[3];
  if (!f) die('usage: verify <file.stu>');
  const bad = verify(f, keyFromHeader());
  if (bad) die(bad);
  console.log('OK: ' + f + ' is signed with the key in UpdateKey.h');
} else {
  console.log('usage: node SmartThermal/tools/sign_update.js keygen | pubkey | sign <firmware.bin> | verify <file.stu>');
  process.exit(cmd ? 1 : 0);
}
