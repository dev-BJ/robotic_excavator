const names = ["Rotating base", "Shoulder", "Elbow", "Bucket wrist"];
const limits = [
  [0, 180],
  [20, 160],
  [20, 160],
  [0, 160],
];
const joints = document.getElementById("joints");
const sliders = names.map((name, i) => {
  const wrap = document.createElement("div");
  wrap.className = "joint";
  const head = document.createElement("div");
  const title = document.createElement("strong");
  title.textContent = name;
  const value = document.createElement("output");
  value.textContent = "90°";
  head.append(title, value);
  const input = document.createElement("input");
  input.type = "range";
  input.min = limits[i][0];
  input.max = limits[i][1];
  input.value = 90;
  input.addEventListener("input", () => {
    value.textContent = input.value + "°";
    send(`servo,${i},${input.value}`);
  });
  wrap.append(head, input);
  joints.append(wrap);
  return { input, value };
});

let ws = null,
  driveTimer = null,
  driveButton = null;
  
const status = document.getElementById("status");
function connected() {
  return ws && ws.readyState === WebSocket.OPEN;
}

function send(message) {
  if (connected()) ws.send(message);
}

function stopDrive() {
  if (driveTimer !== null) {
    clearInterval(driveTimer);
    driveTimer = null;
  }
  driveButton = null;
  send("stop");
}

function connect() {
  ws = new WebSocket(`ws://${location.hostname}:81/`);
  ws.onopen = () => {
    status.textContent = "Connected";
    status.classList.add("online");
  };
  ws.onmessage = (e) => {
    try {
      const data = JSON.parse(e.data);
      if (data.type === "state" && Array.isArray(data.angles)) {
        data.angles.forEach((angle, i) => {
          if (sliders[i] && document.activeElement !== sliders[i].input) {
            sliders[i].input.value = angle;
            sliders[i].value.textContent = angle + "°";
          }
        });
      }
    } catch (err) {
      console.warn(err);
    }
  };
  ws.onclose = () => {
    stopDrive();
    status.textContent = "Disconnected — reconnecting";
    status.classList.remove("online");
    setTimeout(connect, 1500);
  };
  ws.onerror = () => ws.close();
}
connect();

const speed = document.getElementById("speed");
speed.oninput = () =>
  (document.getElementById("speedValue").textContent = speed.value);

document.querySelectorAll(".pad [data-l]").forEach((button) => {

  function start(e) {
    e.preventDefault();
    if (!connected()) return;
    stopDrive();
    driveButton = button;
    button.setPointerCapture(e.pointerId);
    const transmit = () => {
      const factor = Number(speed.value) / 180;
      const l = Math.round(Number(button.dataset.l) * factor),
        r = Math.round(Number(button.dataset.r) * factor);
      send(`drive,${l},${r}`);
    };
    transmit();
    driveTimer = setInterval(transmit, 100);
  }

  button.addEventListener("pointerdown", start);
  button.addEventListener("pointerup", stopDrive);
  button.addEventListener("pointercancel", stopDrive);
  button.addEventListener("lostpointercapture", stopDrive);
});

document.getElementById("stop").onclick = stopDrive;
// document.getElementById("home").onclick = () => send("home");
window.addEventListener("blur", stopDrive);
document.addEventListener("visibilitychange", () => {
  if (document.hidden) stopDrive();
});
