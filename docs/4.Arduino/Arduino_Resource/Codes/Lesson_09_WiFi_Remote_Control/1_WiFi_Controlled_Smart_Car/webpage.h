#ifndef WEBPAGE_H
#define WEBPAGE_H

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head>
<meta name="viewport" content="width=device-width,initial-scale=1">
<style>
body{font-family:Arial;text-align:center;background:#f4f4f4;margin:10px}
.card{background:#fff;border-radius:12px;padding:10px;max-width:500px;margin:auto}
.grid{display:grid;grid-template-columns:repeat(3,1fr);gap:10px}
.mode-grid{display:grid;grid-template-columns:repeat(2,1fr);gap:8px;margin-bottom:10px}
button{height:70px;font-size:20px;border:none;border-radius:12px;color:#fff;cursor:pointer}
.mode-btn{height:45px;font-size:16px;background:#3F51B5}
.f{background:#4CAF50}.b{background:#F44336}.l{background:#FF9800}
.r{background:#2196F3}.s{background:#666}.x{background:#009688}.v{background:#9C27B0}
</style></head><body>
<div class="card">
<h2>ESP32 Smart Car</h2>
<p>Ultrasonic: <span id="d">0</span> cm</p>
<p id="st">Status: Manual</p>

<div class="mode-grid">
<button class="mode-btn" onclick="setMode('line')">Line Track</button>
<button class="mode-btn" onclick="setMode('avoid')">Avoidance</button>
<button class="mode-btn" onclick="setMode('follow')">Follow</button>
<button class="mode-btn" onclick="setMode('manual')">Manual Mode</button>
</div>

<div class="grid">
<!-- Pan-L and Pan-R turn the pan servo left / right -->
<button class="v" onclick="cmd('servo_plus')">Pan-L</button>
<button class="f" onmousedown="cmd('forward')" onmouseup="cmd('stop')" ontouchstart="cmd('forward')" ontouchend="cmd('stop')">↑</button>
<button class="v" onclick="cmd('servo_minus')">Pan-R</button>

<button class="l" onmousedown="cmd('left')" onmouseup="cmd('stop')" ontouchstart="cmd('left')" ontouchend="cmd('stop')">←</button>
<button class="s" onclick="cmd('stop')">■</button>
<button class="r" onmousedown="cmd('right')" onmouseup="cmd('stop')" ontouchstart="cmd('right')" ontouchend="cmd('stop')">→</button>

<!-- These two buttons fully open and close the gripper -->
<button class="x" onclick="cmd('claw_open')">Open</button>
<button class="b" onmousedown="cmd('backward')" onmouseup="cmd('stop')" ontouchstart="cmd('backward')" ontouchend="cmd('stop')">↓</button>
<button class="x" onclick="cmd('claw_close')">Close</button>
</div></div>
<script>
function cmd(c){document.getElementById('st').innerText='Command: '+c;fetch('/cmd?move='+c);}
function setMode(m){document.getElementById('st').innerText='Mode: '+m;fetch('/cmd?mode='+m);}
setInterval(()=>{fetch('/distance').then(r=>r.text()).then(t=>document.getElementById('d').innerText=t);},500);
</script></body></html>
)rawliteral";

#endif
