(() => {
  const GAME_ORDER = ["sor1", "sor2", "sor3"];

  const EDITIONS = {
    sor1: {
      shortLabel: "SoR 1",
      usa: {
        title: "Streets of Rage",
        year: "1991 · 1 to 2 Players",
        region: "USA (Genesis)",
        statusLabel: "Playable Now",
        statusClass: "pill-live",
        front: "media/covers/SOR1.png",
        spine: "media/covers/SOR1_spine.png",
        back: "media/covers/SOR1_back.png",
        timing: "60 Hz Full Speed",
        audio: "Gapless Stereo / Live FM Synth",
        display: "Smooth (No Flicker) / Original",
        pad: "6-Button QoL / Classic / Custom",
        save: "Top 10 High Scores & Stage Select",
        highlight:
          "Team up as Adam, Axel, and Blaze across all 8 stages, pull off two-player vault throws, call the police cruiser rocket barrage, and chase both endings.",
      },
      jp: {
        title: "Bare Knuckle",
        year: "1991 · 1 to 2 Players",
        region: "Japan (Mega Drive)",
        statusLabel: "Playable Now",
        statusClass: "pill-live",
        front: "media/covers/SOR1_JP.png",
        spine: "media/covers/SOR1_JP_spine.png",
        back: "media/covers/SOR1_back.png",
        timing: "60 Hz Full Speed",
        audio: "Gapless Stereo / Live FM Synth",
        display: "Smooth (No Flicker) / Original",
        pad: "6-Button QoL / Classic / Custom",
        save: "Separate Japanese High Scores",
        highlight:
          "Flip straight to the original Japanese Mega Drive release with its Bare Knuckle title screen, Japanese script, and classic painted box art.",
      },
    },
    sor2: {
      shortLabel: "SoR 2",
      usa: {
        title: "Streets of Rage 2",
        year: "1992 · Co-Op & 1v1 Duel",
        region: "USA (Genesis)",
        statusLabel: "Playable Now",
        statusClass: "pill-live",
        front: "media/covers/SOR2.png",
        spine: "media/covers/SOR2_spine.png",
        back: "media/covers/SOR2_back.png",
        timing: "60 Hz Full Speed",
        audio: "Gapless Stereo / Live FM Synth",
        display: "Smooth (No Flicker) / Original",
        pad: "6-Button QoL / Classic / Custom",
        save: "Top 10 High Scores & Stage Select",
        highlight:
          "All 8 iconic stages, couch co-op, 8-arena 1v1 Duel Mode, plus Very Easy and Mania difficulties ready to pick in Options right out of the box.",
      },
      jp: {
        title: "Bare Knuckle II",
        year: "1992 · Co-Op & 1v1 Duel",
        region: "Japan (Mega Drive)",
        statusLabel: "Playable Now",
        statusClass: "pill-live",
        front: "media/covers/SOR2_JP.png",
        spine: "media/covers/SOR2_JP_spine.png",
        back: "media/covers/SOR2_back.png",
        timing: "60 Hz Full Speed",
        audio: "Gapless Stereo / Live FM Synth",
        display: "Smooth (No Flicker) / Original",
        pad: "6-Button QoL / Classic / Custom",
        save: "Separate Japanese High Scores",
        highlight:
          "Play as Sammy with original Japanese character names, intro story text, and the fiery Bare Knuckle II Mega Drive cover right on the shelf.",
      },
      eu: {
        title: "Streets of Rage 2",
        year: "1992 · Co-Op & 1v1 Duel",
        region: "Europe (Mega Drive)",
        statusLabel: "Playable Now",
        statusClass: "pill-live",
        front: "media/covers/SOR2.png",
        spine: "media/covers/SOR2_spine.png",
        back: "media/covers/SOR2_back.png",
        timing: "60 Hz default / 50 Hz PAL option",
        audio: "Gapless Stereo / Live FM Synth",
        display: "Smooth (No Flicker) / Original",
        pad: "6-Button QoL / Classic / Custom",
        save: "Separate European High Scores",
        highlight:
          "Enjoy the European release at full 60 Hz speed out of the box, or switch to classic 50 Hz PAL pacing anytime right on the launch card.",
      },
    },
    sor3: {
      shortLabel: "SoR 3",
      usa: {
        title: "Streets of Rage 3",
        year: "1994 · Branching Routes",
        region: "USA (Genesis)",
        statusLabel: "Up Next",
        statusClass: "pill-amber",
        front: "media/covers/SOR3.png",
        spine: "media/covers/SOR3_spine.png",
        back: "media/covers/SOR3_back.png",
        timing: "60 Hz Full Speed",
        audio: "Planned: Gapless Stereo / Live Synth",
        display: "Smooth (No Flicker) / Original",
        pad: "6-Button QoL / Classic / Custom",
        save: "Top 10 High Scores & Stage Select",
        highlight:
          "Coming next to complete the trilogy: sprints, dodge rolls, upgradable Blitz moves, branching Stage 4 to 7 routes, 4 endings, and 7 fighters.",
      },
      jp: {
        title: "Bare Knuckle III",
        year: "1994 · Branching Routes",
        region: "Japan (Mega Drive)",
        statusLabel: "Up Next",
        statusClass: "pill-amber",
        front: "media/covers/SOR3_JP.png",
        spine: "media/covers/SOR3_JP_spine.png",
        back: "media/covers/SOR3_back.png",
        timing: "60 Hz Full Speed",
        audio: "Planned: Gapless Stereo / Live Synth",
        display: "Smooth (No Flicker) / Original",
        pad: "6-Button QoL / Classic / Custom",
        save: "Separate Japanese High Scores",
        highlight:
          "Uncensored Japanese edition with its fairer original difficulty balance, complete story scenes, original outfits, and playable Ash.",
      },
      eu: {
        title: "Streets of Rage 3",
        year: "1994 · Branching Routes",
        region: "Europe (Mega Drive)",
        statusLabel: "Up Next",
        statusClass: "pill-amber",
        front: "media/covers/SOR3.png",
        spine: "media/covers/SOR3_spine.png",
        back: "media/covers/SOR3_back.png",
        timing: "60 Hz default / 50 Hz PAL option",
        audio: "Planned: Gapless Stereo / Live Synth",
        display: "Smooth (No Flicker) / Original",
        pad: "6-Button QoL / Classic / Custom",
        save: "Separate European High Scores",
        highlight:
          "Planned European release running at smooth 60 Hz speed by default with an optional 50 Hz PAL speed toggle on the launch card.",
      },
    },
  };

  const FIGHTERS = {
    max: {
      name: "Max Thunder",
      note: "Grappler · Heavyweight",
      sprite: "media/fighters/fighter-max.png",
      stats: { power: 3, tech: 2, speed: 1, jump: 1, stamina: 3 },
      blurb:
        "Heavyweight wrecker built for throws. Lock in a spinning backbreaker, atomic drop, or thunder tackle to clear the whole lane.",
    },
    axel: {
      name: "Axel Stone",
      note: "All-Rounder · Grand Upper",
      sprite: "media/fighters/fighter-axel.png",
      stats: { power: 2, tech: 3, speed: 2, jump: 1, stamina: 2 },
      blurb:
        "The balanced brawler across all three games. Fire Dragon Wings and Grand Uppers cleanly in Smooth mode with solid, flicker-free sprites.",
    },
    blaze: {
      name: "Blaze Fielding",
      note: "Balanced · Kikousho",
      sprite: "media/fighters/fighter-blaze.png",
      stats: { power: 2, tech: 2, speed: 2, jump: 2, stamina: 2 },
      blurb:
        "Quick combos, sharp suplex throws, and nimble footing that shine across solo and couch co-op runs alike.",
    },
    skate: {
      name: "Skate / Sammy",
      note: "Speed · Bare Knuckle II",
      sprite: "media/fighters/fighter-skate.png",
      stats: { power: 1, tech: 2, speed: 3, jump: 3, stamina: 1 },
      blurb:
        "Known as Skate in the West and Sammy in Japan. Flip the edition switch to Japan on the launch card to restore his original nameplate.",
    },
  };

  const PAD_MAPS = {
    qol: {
      label: "6-Button QoL",
      X: { title: "Spin Back Attack", desc: "Pulls off the rear-clearing back attack with one reliable thumb press, no awkward two-button mash required." },
      Y: { title: "Open to Remap", desc: "Assign any move you like from the launch card's custom control setup." },
      Z: { title: "Open to Remap", desc: "Save your preferred layout separately for Player 1 and Player 2." },
      A: { title: "Special / Police Call", desc: "Fires your crowd-clearing special move, or calls the police cruiser rocket barrage in SoR 1." },
      B: { title: "Attack / Pick Up", desc: "Main combo punch, weapon swing, and ground item pickup button." },
      C: { title: "Jump", desc: "Vertical jump, flying jump kick, and air control." },
      L: { title: "Hold with R + Start to Exit", desc: "Returns straight to the 3D box shelf from inside any game." },
      R: { title: "Hold with L + Start to Exit", desc: "Saves your scores and returns cleanly to the collection menu." },
    },
    classic: {
      label: "Classic 3-Btn",
      X: { title: "Special (Mirrors A)", desc: "Matches the classic 3-button Genesis controller layout across the upper row." },
      Y: { title: "Attack (Mirrors B)", desc: "Duplicate punch button if you prefer playing on the upper row." },
      Z: { title: "Jump (Mirrors C)", desc: "Duplicate jump button if you prefer playing on the upper row." },
      A: { title: "Special / Police Call", desc: "Classic special attack button with original 3-button rules." },
      B: { title: "Attack / Pick Up", desc: "Classic punch and pickup button. Press B and C together for back attacks." },
      C: { title: "Jump", desc: "Classic jump button." },
      L: { title: "Hold with R + Start to Exit", desc: "Hold L + R + Start anytime to jump back to the 3D shelf." },
      R: { title: "Hold with L + Start to Exit", desc: "Hold L + R + Start anytime to jump back to the 3D shelf." },
    },
  };

  const SOUNDTRACKS = {
    sor2: {
      label: "SoR 2 OST",
      tracks: [
        { num: "01", title: "Go Straight", composer: "Yuzo Koshiro", context: "Stage 1", length: "89.7 s loop", level: 0.92 },
        { num: "02", title: "Go Straight (Alternate)", composer: "Yuzo Koshiro", context: "Alternate mix", length: "74.8 s loop", level: 0.88 },
        { num: "03", title: "Never Return Alive", composer: "Yuzo Koshiro", context: "Boss theme", length: "104.7 s loop", level: 0.94 },
        { num: "04", title: "In the Bar", composer: "Yuzo Koshiro", context: "SoR 2 OST", length: "36.0 s loop", level: 0.72 },
        { num: "05", title: "In the Bar (Alternate)", composer: "Yuzo Koshiro", context: "Alternate mix", length: "43.3 s loop", level: 0.74 },
        { num: "06", title: "Jungle Base", composer: "Yuzo Koshiro, Motohiro Kawashima", context: "Co-composed", length: "104.7 s loop", level: 0.9 },
        { num: "07", title: "Slow Moon", composer: "Yuzo Koshiro", context: "SoR 2 OST", length: "67.3 s loop", level: 0.74 },
        { num: "08", title: "Spin on the Bridge", composer: "Yuzo Koshiro", context: "SoR 2 OST", length: "128.2 s loop", level: 0.82 },
        { num: "09", title: "Too Deep", composer: "Yuzo Koshiro", context: "SoR 2 OST", length: "104.4 s loop", level: 0.78 },
        { num: "10", title: "Little Money Avenue", composer: "Motohiro Kawashima", context: "SoR 2 OST", length: "85.4 s loop", level: 0.84 },
        { num: "11", title: "S.O.R. Super Mix", composer: "Yuzo Koshiro", context: "Medley", length: "153.8 s loop", level: 0.9 },
        { num: "12", title: "Round Clear", composer: "Yuzo Koshiro", context: "Fanfare", length: "5.6 s loop", level: 0.76 },
        { num: "13", title: "Wave 131", composer: "Yuzo Koshiro", context: "SoR 2 OST", length: "89.7 s loop", level: 0.85 },
        { num: "14", title: "Max Man", composer: "Motohiro Kawashima", context: "SoR 2 OST", length: "57.7 s loop", level: 0.92 },
        { num: "15", title: "Dreamer", composer: "Yuzo Koshiro", context: "SoR 2 OST", length: "59.8 s loop", level: 0.8 },
        { num: "16", title: "Under Logic", composer: "Yuzo Koshiro", context: "SoR 2 OST", length: "44.9 s loop", level: 0.86 },
        { num: "17", title: "Never Return Alive (Round 1)", composer: "Yuzo Koshiro", context: "Boss variant", length: "104.7 s loop", level: 0.93 },
        { num: "18", title: "Revenge of Mr. X", composer: "Yuzo Koshiro", context: "SoR 2 OST", length: "29.9 s loop", level: 0.95 },
        { num: "19", title: "Alien Power", composer: "Yuzo Koshiro", context: "SoR 2 OST", length: "89.7 s loop", level: 0.88 },
        { num: "20", title: "Expander", composer: "Motohiro Kawashima", context: "SoR 2 OST", length: "70.5 s loop", level: 0.91 },
        { num: "21", title: "Ready Funk", composer: "Yuzo Koshiro", context: "SoR 2 OST", length: "44.9 s loop", level: 0.83 },
        { num: "22", title: "Ready Funk (Round 2)", composer: "Yuzo Koshiro", context: "Extended mix", length: "25-pass loop", level: 0.84 },
        { num: "23", title: "Player Select", composer: "Yuzo Koshiro", context: "Shelf menu music", length: "19.2 s loop", level: 0.76 },
        { num: "24", title: "Game Over", composer: "Yuzo Koshiro", context: "Jingle", length: "Jingle", level: 0.65 },
        { num: "25", title: "Back to the Industry", composer: "Yuzo Koshiro", context: "SoR 2 OST", length: "29.9 s loop", level: 0.82 },
        { num: "26", title: "Good End", composer: "Yuzo Koshiro", context: "Ending theme", length: "38.4 s loop", level: 0.7 },
      ],
    },
    sor1: {
      label: "SoR 1 OST",
      tracks: [
        { num: "01", title: "The Street of Rage", composer: "Yuzo Koshiro", context: "Title", length: "98.7 s", level: 0.82 },
        { num: "02", title: "Player Select", composer: "Yuzo Koshiro", context: "Select", length: "76.9 s loop", level: 0.75 },
        { num: "03", title: "Fighting in the Street", composer: "Yuzo Koshiro", context: "Round 1", length: "142.1 s loop", level: 0.92 },
        { num: "04", title: "Dilapidated Town", composer: "Yuzo Koshiro", context: "Round 2", length: "96.1 s loop", level: 0.86 },
        { num: "05", title: "Moon Beach", composer: "Yuzo Koshiro", context: "Round 3", length: "134.6 s loop", level: 0.8 },
        { num: "06", title: "Keep the Groovin'", composer: "Yuzo Koshiro", context: "Round 4", length: "76.9 s loop", level: 0.88 },
        { num: "07", title: "Beatnik on the Ship", composer: "Yuzo Koshiro", context: "Round 5", length: "123.9 s loop", level: 0.84 },
        { num: "08", title: "Stealthy Steps", composer: "Yuzo Koshiro", context: "Round 6", length: "85.4 s loop", level: 0.78 },
        { num: "09", title: "Violent Breathing", composer: "Yuzo Koshiro", context: "Round 7", length: "52.3 s loop", level: 0.9 },
        { num: "10", title: "The Last Soul", composer: "Yuzo Koshiro", context: "Round 8", length: "96.1 s loop", level: 0.89 },
        { num: "11", title: "Attack the Barbarian", composer: "Yuzo Koshiro", context: "Boss", length: "67.3 s loop", level: 0.94 },
        { num: "12", title: "Big Boss", composer: "Yuzo Koshiro", context: "Last Boss", length: "29.9 s loop", level: 0.96 },
        { num: "13", title: "Round Clear", composer: "Yuzo Koshiro", context: "Round Clear", length: "Jingle", level: 0.72 },
        { num: "14", title: "Round Clear (Name Entry)", composer: "Yuzo Koshiro", context: "Name Entry", length: "Jingle", level: 0.7 },
        { num: "15", title: "Game Over", composer: "Yuzo Koshiro", context: "Game Over", length: "Jingle", level: 0.62 },
        { num: "16", title: "You Became the Bad Guy!", composer: "Yuzo Koshiro", context: "Bad Ending", length: "230.7 s loop", level: 0.74 },
        { num: "17", title: "My Little Baby", composer: "Yuzo Koshiro", context: "Good Ending", length: "37.9 s loop", level: 0.7 },
      ],
    },
  };

  const reducedMotion = window.matchMedia("(prefers-reduced-motion: reduce)").matches;

  // --- Interactive 3D Clamshell Shelf ---
  let activeGame = "sor2";
  let activeRegion = "usa";
  let activeAngle = "front";
  let spinPulse = 0;

  const PRESET_ANGLES = {
    front: { rx: 4, ry: -18 },
    spine: { rx: 2, ry: 88 },
    back: { rx: 3, ry: 174 },
  };

  const box = document.getElementById("clamshell-box");
  const arena = document.getElementById("carousel-arena");
  const frontImg = document.getElementById("box-front-img");
  const spineImg = document.getElementById("box-spine-img");
  const backImg = document.getElementById("box-back-img");
  const reflImg = document.getElementById("box-reflection-img");

  const prevBtn = document.getElementById("neighbor-prev");
  const nextBtn = document.getElementById("neighbor-next");
  const prevImg = document.getElementById("neighbor-prev-img");
  const nextImg = document.getElementById("neighbor-next-img");
  const prevLabel = document.getElementById("neighbor-prev-label");
  const nextLabel = document.getElementById("neighbor-next-label");

  const cardTitle = document.getElementById("card-title");
  const cardYear = document.getElementById("card-year");
  const cardStatus = document.getElementById("card-status");
  const cardHighlight = document.getElementById("card-highlight");
  const cardRegion = document.getElementById("card-region");
  const cardTiming = document.getElementById("card-timing");
  const cardAudio = document.getElementById("card-audio");
  const cardDisplay = document.getElementById("card-display");
  const cardPad = document.getElementById("card-pad");
  const cardSave = document.getElementById("card-save");

  const gameButtons = Array.from(document.querySelectorAll("[data-shelf-game]"));
  const regionButtons = Array.from(document.querySelectorAll("[data-shelf-region]"));
  const angleButtons = Array.from(document.querySelectorAll("[data-shelf-angle]"));

  function applyBoxRotation(rx, ry) {
    if (!box) return;
    box.style.transform = `rotateY(${ry}deg) rotateX(${rx}deg)`;
  }

  function renderShelf(triggerFlip = false) {
    const gameSet = EDITIONS[activeGame];
    if (!gameSet[activeRegion]) {
      activeRegion = "usa";
    }
    const data = gameSet[activeRegion];
    const idx = GAME_ORDER.indexOf(activeGame);
    const prevKey = GAME_ORDER[(idx + GAME_ORDER.length - 1) % GAME_ORDER.length];
    const nextKey = GAME_ORDER[(idx + 1) % GAME_ORDER.length];
    const prevData = EDITIONS[prevKey].usa;
    const nextData = EDITIONS[nextKey].usa;

    if (frontImg) {
      frontImg.src = data.front;
      frontImg.alt = `${data.title} (${data.region}) front cover`;
    }
    if (spineImg) {
      spineImg.src = data.spine;
      spineImg.alt = `${data.title} (${data.region}) spine`;
    }
    if (backImg) {
      backImg.src = data.back;
      backImg.alt = `${data.title} back cover`;
    }
    if (reflImg) {
      reflImg.src = activeAngle === "back" ? data.back : data.front;
    }

    if (prevImg) {
      prevImg.src = prevData.front;
      prevImg.alt = `${prevData.title} cover`;
    }
    if (nextImg) {
      nextImg.src = nextData.front;
      nextImg.alt = `${nextData.title} cover`;
    }
    if (prevLabel) prevLabel.textContent = EDITIONS[prevKey].shortLabel;
    if (nextLabel) nextLabel.textContent = EDITIONS[nextKey].shortLabel;

    if (cardTitle) cardTitle.textContent = data.title;
    if (cardYear) cardYear.textContent = data.year;
    if (cardStatus) {
      cardStatus.textContent = data.statusLabel;
      cardStatus.className = `status-pill ${data.statusClass}`;
    }
    if (cardHighlight) cardHighlight.textContent = data.highlight;
    if (cardRegion) cardRegion.textContent = data.region;
    if (cardTiming) cardTiming.textContent = data.timing;
    if (cardAudio) cardAudio.textContent = data.audio;
    if (cardDisplay) cardDisplay.textContent = data.display;
    if (cardPad) cardPad.textContent = data.pad;
    if (cardSave) cardSave.textContent = data.save;

    const preset = PRESET_ANGLES[activeAngle] || PRESET_ANGLES.front;
    if (triggerFlip && !reducedMotion && activeAngle === "front") {
      spinPulse = (spinPulse + 1) % 2;
      applyBoxRotation(preset.rx + 2, preset.ry + (spinPulse ? 14 : -14));
      window.setTimeout(() => applyBoxRotation(preset.rx, preset.ry), 130);
    } else {
      applyBoxRotation(preset.rx, preset.ry);
    }
    if (box) box.setAttribute("data-angle", activeAngle);

    gameButtons.forEach((btn) => {
      btn.setAttribute("aria-pressed", String(btn.dataset.shelfGame === activeGame));
    });
    regionButtons.forEach((btn) => {
      const region = btn.dataset.shelfRegion || "";
      btn.disabled = !gameSet[region];
      btn.setAttribute("aria-pressed", String(region === activeRegion));
    });
    angleButtons.forEach((btn) => {
      btn.setAttribute("aria-pressed", String(btn.dataset.shelfAngle === activeAngle));
    });
  }

  gameButtons.forEach((btn) => {
    btn.addEventListener("click", () => {
      activeGame = btn.dataset.shelfGame || "sor2";
      renderShelf(true);
    });
  });

  if (prevBtn) {
    prevBtn.addEventListener("click", () => {
      const idx = GAME_ORDER.indexOf(activeGame);
      activeGame = GAME_ORDER[(idx + GAME_ORDER.length - 1) % GAME_ORDER.length];
      renderShelf(true);
    });
  }

  if (nextBtn) {
    nextBtn.addEventListener("click", () => {
      const idx = GAME_ORDER.indexOf(activeGame);
      activeGame = GAME_ORDER[(idx + 1) % GAME_ORDER.length];
      renderShelf(true);
    });
  }

  regionButtons.forEach((btn) => {
    btn.addEventListener("click", () => {
      if (btn.disabled) return;
      activeRegion = btn.dataset.shelfRegion || "usa";
      renderShelf(true);
    });
  });

  angleButtons.forEach((btn) => {
    btn.addEventListener("click", () => {
      activeAngle = btn.dataset.shelfAngle || "front";
      renderShelf(false);
    });
  });

  // Pointer drag tilt on the 3D clamshell
  if (arena && box) {
    let dragging = false;
    let startX = 0;
    let startY = 0;

    arena.addEventListener("pointerdown", (evt) => {
      if (evt.target.closest("button")) return;
      dragging = true;
      startX = evt.clientX;
      startY = evt.clientY;
      box.classList.add("is-dragging");
      arena.setPointerCapture(evt.pointerId);
    });

    arena.addEventListener("pointermove", (evt) => {
      if (!dragging) return;
      const preset = PRESET_ANGLES[activeAngle] || PRESET_ANGLES.front;
      const dx = evt.clientX - startX;
      const dy = evt.clientY - startY;
      const ry = preset.ry + Math.max(-90, Math.min(90, dx * 0.45));
      const rx = preset.rx + Math.max(-22, Math.min(22, -dy * 0.25));
      applyBoxRotation(rx, ry);
    });

    function endDrag() {
      if (!dragging) return;
      dragging = false;
      box.classList.remove("is-dragging");
      const preset = PRESET_ANGLES[activeAngle] || PRESET_ANGLES.front;
      applyBoxRotation(preset.rx, preset.ry);
    }

    arena.addEventListener("pointerup", endDrag);
    arena.addEventListener("pointercancel", endDrag);
  }

  renderShelf(false);

  // --- Interactive Fighter Roster ---
  let activeFighter = "axel";
  const fighterButtons = Array.from(document.querySelectorAll("[data-fighter]"));
  const fighterSprite = document.getElementById("fighter-sprite");
  const fighterName = document.getElementById("fighter-name");
  const fighterNote = document.getElementById("fighter-note");
  const fighterBlurb = document.getElementById("fighter-blurb");
  const statEls = {
    power: { label: "Power", el: document.getElementById("stat-power") },
    tech: { label: "Technique", el: document.getElementById("stat-tech") },
    speed: { label: "Speed", el: document.getElementById("stat-speed") },
    jump: { label: "Jump", el: document.getElementById("stat-jump") },
    stamina: { label: "Stamina", el: document.getElementById("stat-stamina") },
  };

  function renderFighter() {
    const f = FIGHTERS[activeFighter];
    if (fighterSprite) {
      fighterSprite.src = f.sprite;
      fighterSprite.alt = `${f.name} character select sprite`;
    }
    if (fighterName) fighterName.textContent = f.name;
    if (fighterNote) fighterNote.textContent = f.note;
    if (fighterBlurb) fighterBlurb.textContent = f.blurb;

    Object.keys(statEls).forEach((key) => {
      const entry = statEls[key];
      if (!entry.el) return;
      const value = f.stats[key];
      entry.el.setAttribute("aria-label", `${entry.label} ${value} out of 3`);
      Array.from(entry.el.querySelectorAll(".stat-pip")).forEach((pip, idx) => {
        pip.classList.toggle("filled", idx < value);
      });
    });

    fighterButtons.forEach((btn) => {
      btn.setAttribute("aria-pressed", String(btn.dataset.fighter === activeFighter));
    });
  }

  fighterButtons.forEach((btn) => {
    btn.addEventListener("click", () => {
      activeFighter = btn.dataset.fighter || "axel";
      renderFighter();
    });
  });

  renderFighter();

  // --- Interactive SVG Saturn Model 2 Pad ---
  let activePadMode = "qol";
  let activePadBtn = "X";

  const padModeButtons = Array.from(document.querySelectorAll("[data-pad-mode]"));
  const padKeyTriggers = Array.from(document.querySelectorAll("[data-pad-btn]"));
  const padReadoutKey = document.getElementById("pad-readout-key");
  const padTitle = document.getElementById("pad-readout-title");
  const padDesc = document.getElementById("pad-readout-desc");

  function renderPad() {
    const profile = PAD_MAPS[activePadMode];
    const info = profile[activePadBtn];
    if (padReadoutKey) {
      const kind = activePadBtn === "L" || activePadBtn === "R" ? "Trigger" : "Button";
      padReadoutKey.textContent = `${activePadBtn} ${kind} · ${profile.label}`;
    }
    if (padTitle) padTitle.textContent = info.title;
    if (padDesc) padDesc.textContent = info.desc;

    padModeButtons.forEach((btn) => {
      btn.setAttribute("aria-pressed", String(btn.dataset.padMode === activePadMode));
    });
    padKeyTriggers.forEach((el) => {
      el.setAttribute("aria-pressed", String(el.dataset.padBtn === activePadBtn));
    });
  }

  padModeButtons.forEach((btn) => {
    btn.addEventListener("click", () => {
      activePadMode = btn.dataset.padMode || "qol";
      renderPad();
    });
  });

  padKeyTriggers.forEach((el) => {
    const select = () => {
      activePadBtn = el.dataset.padBtn || "X";
      renderPad();
    };
    el.addEventListener("click", select);
    el.addEventListener("keydown", (evt) => {
      if (evt.key === "Enter" || evt.key === " ") {
        evt.preventDefault();
        select();
      }
    });
  });

  renderPad();

  // --- Sound Room Interactive Tracklist Explorer ---
  let activeOstGame = "sor2";
  let activeTrackIdx = 0;
  let ostSynthMode = false;

  const ostGameButtons = Array.from(document.querySelectorAll("[data-ost-game]"));
  const ostModeToggle = document.getElementById("ost-mode-toggle");
  const ostModeLabel = document.getElementById("ost-mode-label");
  const trackListEl = document.getElementById("track-list");
  const npEyebrow = document.getElementById("np-eyebrow");
  const npTitle = document.getElementById("np-title");
  const npCredit = document.getElementById("np-credit");
  const vuLeft = Array.from(document.querySelectorAll("#vu-left .vu-seg"));
  const vuRight = Array.from(document.querySelectorAll("#vu-right .vu-seg"));

  function paintVu(bars, count) {
    bars.forEach((seg, i) => {
      seg.classList.remove("lit-green", "lit-amber", "lit-red");
      if (i < count) {
        if (i < 6) seg.classList.add("lit-green");
        else if (i < 8) seg.classList.add("lit-amber");
        else seg.classList.add("lit-red");
      }
    });
  }

  let vuPhase = 0;
  function updateVu() {
    const ost = SOUNDTRACKS[activeOstGame];
    const track = ost.tracks[activeTrackIdx] || ost.tracks[0];
    const base = Math.round(track.level * 9);
    if (reducedMotion) {
      paintVu(vuLeft, base);
      paintVu(vuRight, Math.max(2, base - 1));
      return;
    }
    vuPhase += 0.65;
    const wobbleL = Math.round(Math.sin(vuPhase * 1.9) * 1.6);
    const wobbleR = Math.round(Math.cos(vuPhase * 2.3 + 0.8) * 1.7);
    const boost = ostSynthMode ? 0 : 1;
    paintVu(vuLeft, Math.max(2, Math.min(10, base + wobbleL + boost)));
    paintVu(vuRight, Math.max(2, Math.min(10, base + wobbleR)));
  }

  function renderSoundRoom() {
    const ost = SOUNDTRACKS[activeOstGame];
    if (activeTrackIdx >= ost.tracks.length) activeTrackIdx = 0;
    const current = ost.tracks[activeTrackIdx];

    if (npEyebrow) {
      const modeName = ostSynthMode ? "Live FM Synth" : "Streamed Stereo";
      npEyebrow.textContent = `${ost.label} · ${modeName}`;
    }
    if (npTitle) npTitle.textContent = current.title;
    if (npCredit) {
      npCredit.textContent = `By ${current.composer} · ${current.context} · ${current.length}`;
    }

    if (ostModeToggle && ostModeLabel) {
      ostModeToggle.setAttribute("aria-pressed", String(ostSynthMode));
      ostModeLabel.textContent = ostSynthMode ? "Live FM Synth" : "Streamed Stereo";
    }

    ostGameButtons.forEach((btn) => {
      btn.setAttribute("aria-pressed", String(btn.dataset.ostGame === activeOstGame));
    });

    if (trackListEl) {
      trackListEl.innerHTML = "";
      ost.tracks.forEach((track, idx) => {
        const btn = document.createElement("button");
        btn.type = "button";
        btn.className = "track-item";
        btn.setAttribute("role", "option");
        btn.setAttribute("aria-selected", String(idx === activeTrackIdx));

        const num = document.createElement("span");
        num.className = "track-num";
        num.textContent = track.num;

        const title = document.createElement("span");
        title.className = "track-title";
        title.textContent = track.title;

        const dur = document.createElement("span");
        dur.className = "track-dur";
        dur.textContent = track.length;

        btn.append(num, title, dur);
        btn.addEventListener("click", () => {
          activeTrackIdx = idx;
          renderSoundRoom();
        });
        trackListEl.appendChild(btn);
      });
    }

    updateVu();
  }

  ostGameButtons.forEach((btn) => {
    btn.addEventListener("click", () => {
      activeOstGame = btn.dataset.ostGame || "sor2";
      activeTrackIdx = 0;
      renderSoundRoom();
    });
  });

  if (ostModeToggle) {
    ostModeToggle.addEventListener("click", () => {
      ostSynthMode = !ostSynthMode;
      renderSoundRoom();
    });
  }

  renderSoundRoom();
  if (!reducedMotion) {
    window.setInterval(updateVu, 220);
  }

  // --- Screenshot Wall Filter ---
  const filterButtons = Array.from(document.querySelectorAll("[data-gallery-filter]"));
  const galleryItems = Array.from(document.querySelectorAll("[data-gallery-item]"));

  filterButtons.forEach((btn) => {
    btn.addEventListener("click", () => {
      const cat = btn.dataset.galleryFilter || "all";
      filterButtons.forEach((b) => b.setAttribute("aria-pressed", String(b === btn)));
      galleryItems.forEach((item) => {
        const itemCat = item.dataset.galleryCat || "";
        item.hidden = cat !== "all" && itemCat !== cat;
      });
    });
  });

  // --- Accessible Lightbox Modal ---
  const lightbox = document.getElementById("lightbox");
  const lightboxImg = document.getElementById("lightbox-img");
  const lightboxCounter = document.getElementById("lightbox-counter");
  const lightboxCaption = document.getElementById("lightbox-caption");
  const btnPrev = document.getElementById("lightbox-prev");
  const btnNext = document.getElementById("lightbox-next");
  const btnClose = document.getElementById("lightbox-close");
  const triggers = Array.from(document.querySelectorAll("[data-lightbox-src]"));

  let activePool = [];
  let currentIndex = -1;
  let lastTrigger = null;

  function pad2(n) {
    return String(n).padStart(2, "0");
  }

  function showSlide(index) {
    if (!activePool.length || !lightbox || !lightboxImg || !lightboxCaption) return;
    currentIndex = (index + activePool.length) % activePool.length;
    const el = activePool[currentIndex];
    lightboxImg.src = el.dataset.lightboxSrc || "";
    const innerImg = el.querySelector("img");
    lightboxImg.alt = innerImg ? innerImg.alt : "Sega Saturn screenshot";
    lightboxCaption.textContent = el.dataset.lightboxCaption || "";
    if (lightboxCounter) {
      lightboxCounter.textContent = `${pad2(currentIndex + 1)} / ${pad2(activePool.length)}`;
    }
    lightbox.hidden = false;
  }

  function closeLightbox() {
    if (!lightbox) return;
    lightbox.hidden = true;
    currentIndex = -1;
    if (lastTrigger) {
      lastTrigger.focus();
      lastTrigger = null;
    }
  }

  triggers.forEach((el) => {
    el.addEventListener("click", () => {
      lastTrigger = el;
      const insideGallery = Boolean(el.closest("[data-gallery-item]"));
      if (insideGallery) {
        activePool = galleryItems
          .filter((item) => !item.hidden)
          .map((item) => item.querySelector("[data-lightbox-src]"))
          .filter(Boolean);
      } else {
        activePool = triggers;
      }
      const idx = activePool.indexOf(el);
      showSlide(idx >= 0 ? idx : 0);
      if (btnClose) btnClose.focus();
    });
  });

  if (btnPrev) btnPrev.addEventListener("click", () => showSlide(currentIndex - 1));
  if (btnNext) btnNext.addEventListener("click", () => showSlide(currentIndex + 1));
  if (btnClose) btnClose.addEventListener("click", closeLightbox);

  if (lightbox) {
    lightbox.addEventListener("click", (evt) => {
      if (evt.target === lightbox) closeLightbox();
    });
  }

  document.addEventListener("keydown", (evt) => {
    if (!lightbox || lightbox.hidden) return;
    if (evt.key === "Escape") closeLightbox();
    else if (evt.key === "ArrowLeft") showSlide(currentIndex - 1);
    else if (evt.key === "ArrowRight") showSlide(currentIndex + 1);
  });
})();
