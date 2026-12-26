(() => {
  const EDITIONS = {
    sor1: {
      usa: {
        title: "Streets of Rage",
        year: "1991 · SOR1.BIN",
        region: "USA ($A0)",
        statusLabel: "Whole Game in Mednafen · M3",
        statusClass: "tag-slice",
        front: "media/covers/SOR1.png",
        spine: "media/covers/SOR1_spine.png",
        back: "media/covers/SOR1_back.png",
        timing: "60 Hz NTSC",
        audio: "Streamed + Live SFX / Synthesized FM",
        display: "Smooth Saturn / Original Limits",
        pad: "6-Button QoL (X = B+C) / Classic / Custom",
        save: "SOR_COLL_01 (Scores and stage unlocks)",
        blurb:
          "All four .PAK archives load at boot, so Axel, Blaze, and Adam fight through the whole campaign while only the music reads the CD.",
      },
      jp: {
        title: "Bare Knuckle",
        year: "1991 · SOR1.BIN",
        region: "JAPAN ($20)",
        statusLabel: "Whole Game in Mednafen · M3",
        statusClass: "tag-slice",
        front: "media/covers/SOR1_JP.png",
        spine: "media/covers/SOR1_JP_spine.png",
        back: "media/covers/SOR1_back.png",
        timing: "60 Hz NTSC",
        audio: "Streamed + Live SFX / Synthesized FM",
        display: "Smooth Saturn / Original Limits",
        pad: "6-Button QoL (X = B+C) / Classic / Custom",
        save: "SOR_COLL_01 (Scores and stage unlocks)",
        blurb:
          "Japanese title screen and script selected from the World cartridge via version byte $20.",
      },
    },
    sor2: {
      usa: {
        title: "Streets of Rage 2",
        year: "1992 · SOR2.BIN",
        region: "USA ($A0)",
        statusLabel: "HW Kit Staged · M2.3",
        statusClass: "tag-live",
        front: "media/covers/SOR2.png",
        spine: "media/covers/SOR2_spine.png",
        back: "media/covers/SOR2_back.png",
        timing: "60 Hz NTSC",
        audio: "Streamed + Live SFX / Synthesized FM",
        display: "Smooth Saturn / Original Limits",
        pad: "6-Button QoL (X = B+C) / Classic / Custom",
        save: "SOR_COLL_01 (Scores and Stages 2 to 8)",
        blurb:
          "All 8 stages, 2-player co-op, Duel mode, live FM/PSG effects, and 26 gapless music streams. Staged for physical Saturn sign-off.",
      },
      jp: {
        title: "Bare Knuckle II",
        year: "1992 · SOR2.BIN",
        region: "JAPAN ($20)",
        statusLabel: "HW Kit Staged · M2.3",
        statusClass: "tag-live",
        front: "media/covers/SOR2_JP.png",
        spine: "media/covers/SOR2_JP_spine.png",
        back: "media/covers/SOR2_back.png",
        timing: "60 Hz NTSC",
        audio: "Streamed + Live SFX / Synthesized FM",
        display: "Smooth Saturn / Original Limits",
        pad: "6-Button QoL (X = B+C) / Classic / Custom",
        save: "SOR_COLL_01 (Separate JP high scores)",
        blurb:
          "Play as Sammy with the original Japanese sprites and text, and flip straight to the Bare Knuckle II clamshell cover.",
      },
      eu: {
        title: "Streets of Rage 2",
        year: "1992 · SOR2.BIN",
        region: "EUROPE ($E0)",
        statusLabel: "HW Kit Staged · M2.3",
        statusClass: "tag-live",
        front: "media/covers/SOR2.png",
        spine: "media/covers/SOR2_spine.png",
        back: "media/covers/SOR2_back.png",
        timing: "60 Hz default / 50 Hz pacing option",
        audio: "Streamed + Live SFX / Synthesized FM",
        display: "Smooth Saturn / Original Limits",
        pad: "6-Button QoL (X = B+C) / Classic / Custom",
        save: "SOR_COLL_01 (Separate EU high scores)",
        blurb:
          "Runs at full 60 Hz by default, with a 50 Hz pacing toggle right on the launch card.",
      },
    },
    sor3: {
      usa: {
        title: "Streets of Rage 3",
        year: "1994 · SOR3.BIN",
        region: "USA ($A0)",
        statusLabel: "Planned · M4",
        statusClass: "tag-next",
        front: "media/covers/SOR3.png",
        spine: "media/covers/SOR3_spine.png",
        back: "media/covers/SOR3_back.png",
        timing: "60 Hz NTSC",
        audio: "Planned: Streamed .ADP + Native Z80 Synth",
        display: "Smooth Saturn / Original Limits",
        pad: "6-Button QoL / Classic / Custom",
        save: "SOR_COLL_01 (Scores and stage progress)",
        blurb:
          "Target M4 port: 7 playable and unlockable fighters (Axel, Blaze, Skate, Zan, Roo, Shiva, Ash), sprint, roll, blitz upgrades, and 4 endings.",
      },
      jp: {
        title: "Bare Knuckle III",
        year: "1994 · SOR3.BIN",
        region: "JAPAN ($20)",
        statusLabel: "Planned · M4",
        statusClass: "tag-next",
        front: "media/covers/SOR3_JP.png",
        spine: "media/covers/SOR3_JP_spine.png",
        back: "media/covers/SOR3_back.png",
        timing: "60 Hz NTSC",
        audio: "Planned: Streamed .ADP + Native Z80 Synth",
        display: "Smooth Saturn / Original Limits",
        pad: "6-Button QoL / Classic / Custom",
        save: "SOR_COLL_01 (Separate JP high scores)",
        blurb:
          "Planned Japanese release with its original difficulty curve, cut story scenes, and Ash included alongside Western SoR3.",
      },
      eu: {
        title: "Streets of Rage 3",
        year: "1994 · SOR3.BIN",
        region: "EUROPE ($E0)",
        statusLabel: "Planned · M4",
        statusClass: "tag-next",
        front: "media/covers/SOR3.png",
        spine: "media/covers/SOR3_spine.png",
        back: "media/covers/SOR3_back.png",
        timing: "60 Hz default / 50 Hz speed option",
        audio: "Planned: Streamed .ADP + Native Z80 Synth",
        display: "Smooth Saturn / Original Limits",
        pad: "6-Button QoL / Classic / Custom",
        save: "SOR_COLL_01 (Separate EU high scores)",
        blurb:
          "Planned European edition with 60 Hz default playback and an optional 50 Hz speed setting.",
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
        "Max carries the largest sprite pack in Streets of Rage 2 (157,696 B in whole sectors), fitting comfortably inside the 160 KiB player slot.",
    },
    axel: {
      name: "Axel Stone",
      note: "All-Rounder · Grand Upper",
      sprite: "media/fighters/fighter-axel.png",
      stats: { power: 2, tech: 3, speed: 2, jump: 1, stamina: 2 },
      blurb:
        "Default fighter across all three games. His Dragon Wing and Grand Upper hit cleanly in Smooth Saturn Mode with zero sprite flicker.",
    },
    blaze: {
      name: "Blaze Fielding",
      note: "Balanced · Kikousho",
      sprite: "media/fighters/fighter-blaze.png",
      stats: { power: 2, tech: 2, speed: 2, jump: 2, stamina: 2 },
      blurb:
        "Fast combos, reliable throws, and the highest mobility of the returning trio across SoR1, SoR2, and SoR3.",
    },
    skate: {
      name: "Skate / Sammy",
      note: "Speed · Bare Knuckle II",
      sprite: "media/fighters/fighter-skate.png",
      stats: { power: 1, tech: 2, speed: 3, jump: 3, stamina: 1 },
      blurb:
        "Named Skate in USA/Europe and Sammy in Japan. Selecting the Japan edition on the launch card restores his original nameplate.",
    },
  };

  const PAD_MAPS = {
    qol: {
      X: { title: "X button: Back Attack (B+C)", desc: "Triggers the Genesis B+C back attack with a single thumb press." },
      Y: { title: "Y button: Unassigned (free to remap)", desc: "Leave open or bind any action from the launch card's custom remap screen." },
      Z: { title: "Z button: Unassigned (free to remap)", desc: "Available for custom per-port bindings saved in SOR_COLL_01." },
      A: { title: "A button: Special / Police Call", desc: "Fires your defensive or forward special (and calls the police car in SoR1)." },
      B: { title: "B button: Attack / Pick Up", desc: "Main combo punch, weapon swing, and item pickup button." },
      C: { title: "C button: Jump", desc: "Vertical jump, jump kick, and air control." },
      L: { title: "L trigger: Hold with R+Start to exit", desc: "Return to the 3D box shelf from anywhere inside a running game." },
      R: { title: "R trigger: Hold with L+Start to exit", desc: "Saves progress to Backup RAM and reloads LAUNCHER.BIN cleanly." },
    },
    classic: {
      X: { title: "X button: Special (mirrors A)", desc: "Matches the 3-button Genesis controller layout on a 6-button Saturn pad." },
      Y: { title: "Y button: Attack (mirrors B)", desc: "Classic duplicate binding for players used to upper-row punch layouts." },
      Z: { title: "Z button: Jump (mirrors C)", desc: "Classic duplicate binding for players used to upper-row jump layouts." },
      A: { title: "A button: Special / Police Call", desc: "Original Genesis A button behavior with zero extra macros." },
      B: { title: "B button: Attack / Pick Up", desc: "Original Genesis B button behavior. Press B+C together for back attacks." },
      C: { title: "C button: Jump", desc: "Original Genesis C button behavior." },
      L: { title: "L trigger: Hold with R+Start to exit", desc: "Hold L + R + Start at any time to return to LAUNCHER.BIN." },
      R: { title: "R trigger: Hold with L+Start to exit", desc: "Hold L + R + Start at any time to return to LAUNCHER.BIN." },
    },
  };

  // --- Interactive 3D Clamshell Shelf ---
  let activeGame = "sor2";
  let activeRegion = "usa";
  let activeAngle = "front";

  const box = document.getElementById("clamshell-box");
  const frontImg = document.getElementById("box-front-img");
  const spineImg = document.getElementById("box-spine-img");
  const backImg = document.getElementById("box-back-img");

  const cardTitle = document.getElementById("card-title");
  const cardYear = document.getElementById("card-year");
  const cardStatus = document.getElementById("card-status");
  const cardRegion = document.getElementById("card-region");
  const cardTiming = document.getElementById("card-timing");
  const cardAudio = document.getElementById("card-audio");
  const cardDisplay = document.getElementById("card-display");
  const cardPad = document.getElementById("card-pad");
  const cardSave = document.getElementById("card-save");
  const cardBlurb = document.getElementById("card-blurb");

  const gameButtons = Array.from(document.querySelectorAll("[data-shelf-game]"));
  const regionButtons = Array.from(document.querySelectorAll("[data-shelf-region]"));
  const angleButtons = Array.from(document.querySelectorAll("[data-shelf-angle]"));

  function renderShelf() {
    const gameSet = EDITIONS[activeGame];
    if (!gameSet[activeRegion]) {
      activeRegion = "usa";
    }
    const data = gameSet[activeRegion];

    if (frontImg) {
      frontImg.src = data.front;
      frontImg.alt = `${data.title} (${data.region}) clean-room front cover`;
    }
    if (spineImg) {
      spineImg.src = data.spine;
      spineImg.alt = `${data.title} (${data.region}) clean-room spine`;
    }
    if (backImg) {
      backImg.src = data.back;
      backImg.alt = `${data.title} clean-room back cover`;
    }
    if (box) {
      box.setAttribute("data-angle", activeAngle);
    }

    if (cardTitle) cardTitle.textContent = data.title;
    if (cardYear) cardYear.textContent = data.year;
    if (cardStatus) {
      cardStatus.textContent = data.statusLabel;
      cardStatus.className = `tag ${data.statusClass}`;
    }
    if (cardRegion) cardRegion.textContent = data.region;
    if (cardTiming) cardTiming.textContent = data.timing;
    if (cardAudio) cardAudio.textContent = data.audio;
    if (cardDisplay) cardDisplay.textContent = data.display;
    if (cardPad) cardPad.textContent = data.pad;
    if (cardSave) cardSave.textContent = data.save;
    if (cardBlurb) cardBlurb.textContent = data.blurb;

    gameButtons.forEach((btn) => {
      btn.setAttribute("aria-pressed", String(btn.dataset.shelfGame === activeGame));
    });
    regionButtons.forEach((btn) => {
      const region = btn.dataset.shelfRegion || "";
      const available = Boolean(gameSet[region]);
      btn.disabled = !available;
      btn.setAttribute("aria-pressed", String(region === activeRegion));
    });
    angleButtons.forEach((btn) => {
      btn.setAttribute("aria-pressed", String(btn.dataset.shelfAngle === activeAngle));
    });
  }

  gameButtons.forEach((btn) => {
    btn.addEventListener("click", () => {
      activeGame = btn.dataset.shelfGame || "sor2";
      renderShelf();
    });
  });

  regionButtons.forEach((btn) => {
    btn.addEventListener("click", () => {
      if (btn.disabled) return;
      activeRegion = btn.dataset.shelfRegion || "usa";
      renderShelf();
    });
  });

  angleButtons.forEach((btn) => {
    btn.addEventListener("click", () => {
      activeAngle = btn.dataset.shelfAngle || "front";
      renderShelf();
    });
  });

  renderShelf();

  // --- Interactive Fighter & Saturn 6-Button Pad ---
  let activeFighter = "axel";
  let activePadMode = "qol";
  let activePadBtn = "X";

  const fighterButtons = Array.from(document.querySelectorAll("[data-fighter]"));
  const fighterSprite = document.getElementById("fighter-sprite");
  const fighterName = document.getElementById("fighter-name");
  const fighterNote = document.getElementById("fighter-note");
  const fighterBlurb = document.getElementById("fighter-blurb");
  const statEls = {
    power: document.getElementById("stat-power"),
    tech: document.getElementById("stat-tech"),
    speed: document.getElementById("stat-speed"),
    jump: document.getElementById("stat-jump"),
    stamina: document.getElementById("stat-stamina"),
  };

  function stars(n) {
    return "*".repeat(n) + ".".repeat(3 - n);
  }

  function renderFighter() {
    const f = FIGHTERS[activeFighter];
    if (fighterSprite) {
      fighterSprite.src = f.sprite;
      fighterSprite.alt = `${f.name} Sega Saturn character select sprite`;
    }
    if (fighterName) fighterName.textContent = f.name;
    if (fighterNote) fighterNote.textContent = f.note;
    if (fighterBlurb) fighterBlurb.textContent = f.blurb;
    Object.keys(statEls).forEach((key) => {
      const el = statEls[key];
      if (el) el.textContent = stars(f.stats[key]);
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

  const padModeButtons = Array.from(document.querySelectorAll("[data-pad-mode]"));
  const padKeyButtons = Array.from(document.querySelectorAll("[data-pad-btn]"));
  const padTitle = document.getElementById("pad-readout-title");
  const padDesc = document.getElementById("pad-readout-desc");

  function renderPad() {
    const info = PAD_MAPS[activePadMode][activePadBtn];
    if (padTitle) padTitle.textContent = info.title;
    if (padDesc) padDesc.textContent = info.desc;
    padModeButtons.forEach((btn) => {
      btn.setAttribute("aria-pressed", String(btn.dataset.padMode === activePadMode));
    });
    padKeyButtons.forEach((btn) => {
      btn.setAttribute("aria-pressed", String(btn.dataset.padBtn === activePadBtn));
    });
  }

  padModeButtons.forEach((btn) => {
    btn.addEventListener("click", () => {
      activePadMode = btn.dataset.padMode || "qol";
      renderPad();
    });
  });

  padKeyButtons.forEach((btn) => {
    btn.addEventListener("click", () => {
      activePadBtn = btn.dataset.padBtn || "X";
      renderPad();
    });
  });

  renderFighter();
  renderPad();

  // --- Screenshot Wall Filter ---
  const filterButtons = Array.from(document.querySelectorAll("[data-gallery-filter]"));
  const galleryItems = Array.from(document.querySelectorAll("[data-gallery-item]"));

  filterButtons.forEach((btn) => {
    btn.addEventListener("click", () => {
      const cat = btn.dataset.galleryFilter || "all";
      filterButtons.forEach((b) =>
        b.setAttribute("aria-pressed", String(b === btn))
      );
      galleryItems.forEach((item) => {
        const itemCat = item.dataset.galleryCat || "";
        item.hidden = cat !== "all" && itemCat !== cat;
      });
    });
  });

  // --- Accessible Lightbox ---
  const lightbox = document.getElementById("lightbox");
  const lightboxImg = document.getElementById("lightbox-img");
  const lightboxCaption = document.getElementById("lightbox-caption");
  const btnPrev = document.getElementById("lightbox-prev");
  const btnNext = document.getElementById("lightbox-next");
  const btnClose = document.getElementById("lightbox-close");
  const triggers = Array.from(document.querySelectorAll("[data-lightbox-src]"));
  let currentIndex = -1;

  function showSlide(index) {
    if (!triggers.length || !lightbox || !lightboxImg || !lightboxCaption) return;
    currentIndex = (index + triggers.length) % triggers.length;
    const el = triggers[currentIndex];
    lightboxImg.src = el.dataset.lightboxSrc || "";
    const innerImg = el.querySelector("img");
    lightboxImg.alt = innerImg ? innerImg.alt : "Sega Saturn screenshot";
    lightboxCaption.textContent = el.dataset.lightboxCaption || "";
    lightbox.hidden = false;
  }

  function closeLightbox() {
    if (!lightbox) return;
    lightbox.hidden = true;
    currentIndex = -1;
  }

  triggers.forEach((el, idx) => {
    el.addEventListener("click", () => showSlide(idx));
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
