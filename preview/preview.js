"use strict";

const descriptions = {
  winter: "Kitchen window open 16 minutes. Bedroom 16.8°C. Three lights on.",
  fresh: "Kitchen window open for 2 minutes in winter. Three lights on.",
  cold: "Bedroom 16.8°C. The other rooms are around 20°C. Three lights on.",
  "night-setback": "At night the bedroom can be 16°C while the other rooms stay around 20°C.",
  leaving: "Windows closed. 3 lights are still on.",
  clear: "All windows closed and all lights off.",
  partial: "A window sensor, a light, and the bedroom temperature are unavailable.",
  offline: "Home Assistant updates timed out. The last readings are hidden.",
};
const scenarioButtons = [...document.querySelectorAll("[data-scenario]")];
const themeButtons = [...document.querySelectorAll("[data-theme]")];
const note = document.querySelector("#scenario-note");
const parameters = new URLSearchParams(location.search);
const motion = matchMedia("(prefers-reduced-motion: reduce)");
if (location.protocol === "file:") document.querySelector(".download").hidden = true;
let scenario = Object.hasOwn(descriptions, parameters.get("scenario")) ? parameters.get("scenario") : "winter";
let theme = themeButtons.some(button => button.dataset.theme === parameters.get("theme")) ? parameters.get("theme") : "night";
let frame = 0;
let timer;

function drawScreens() {
  for (const button of themeButtons) {
    const image = button.querySelector("img");
    const suffix = frame ? "-2" : "";
    const source = `screens/${button.dataset.theme}-${scenario}${suffix}.png`;
    if (image.getAttribute("src") !== source) image.src = source;
  }
}

function updateRotation() {
  clearInterval(timer);
  if (scenario === "winter" && !motion.matches) {
    timer = setInterval(() => {
      frame = 1 - frame;
      drawScreens();
    }, 3500);
  }
}

function updateSelection(save = true) {
  for (const button of scenarioButtons) {
    button.setAttribute("aria-pressed", button.dataset.scenario === scenario);
  }
  for (const button of themeButtons) {
    button.setAttribute("aria-pressed", button.dataset.theme === theme);
  }
  note.textContent = descriptions[scenario];
  if (save && location.protocol !== "file:") {
    const url = new URL(location.href);
    url.searchParams.set("theme", theme);
    url.searchParams.set("scenario", scenario);
    history.replaceState({}, "", url);
  }
}

for (const button of scenarioButtons) {
  button.addEventListener("click", () => {
    scenario = button.dataset.scenario;
    frame = 0;
    drawScreens();
    updateRotation();
    updateSelection();
  });
}

for (const button of themeButtons) {
  button.addEventListener("click", () => {
    theme = button.dataset.theme;
    updateSelection();
  });
}

motion.addEventListener("change", () => {
  frame = 0;
  drawScreens();
  updateRotation();
});
drawScreens();
updateRotation();
updateSelection(false);
