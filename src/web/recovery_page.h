#pragma once

#include <Arduino.h>

// Last-resort page compiled into the firmware. Served when neither the SD card
// nor LittleFS has a usable /www/index.html, so the camera can always explain
// itself instead of returning a bare 404.

static const char kRecoveryPage[] PROGMEM = R"HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Quest Camera</title>
<style>
:root{color-scheme:dark}
body{margin:0;padding:2rem 1.25rem;font:16px/1.5 system-ui,-apple-system,sans-serif;background:#111;color:#eee}
main{max-width:32rem;margin:0 auto}
h1{font-size:1.4rem;margin:0 0 .75rem}
p{color:#bbb;margin:.5rem 0}
code{background:#222;padding:.15rem .35rem;border-radius:.25rem}
ul{padding-left:1.1rem;color:#bbb}
</style>
</head>
<body>
<main>
<h1>Quest Camera</h1>
<p>The device is running, but it could not find the web UI.</p>
<ul>
<li>Insert a microSD card formatted as FAT32.</li>
<li>Reinstall the filesystem image: <code>pio run -t uploadfs</code>.</li>
<li>Then reload this page.</li>
</ul>
<p>The camera can still capture photos with the shutter button while this
message is shown. Pull the card to copy them off.</p>
</main>
</body>
</html>)HTML";
