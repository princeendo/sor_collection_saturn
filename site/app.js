(() => {
  const EDITIONS = {
    sor1: {
      usa: {
        title: "Streets of Rage",
        year: "1991 · 1 to 2 Players",
        region: "USA (Genesis)",
        statusLabel: "Playable in Mednafen",
        statusClass: "tag-slice",
        front: "media/covers/SOR1.png",
        spine: "media/covers/SOR1_spine.png",
        back: "media/covers/SOR1_back.png",
        timing: "60 Hz Full Speed",
        audio: "Studio Stream / Live FM Synth",
        display: "Smooth (No Flicker) / Original",
        pad: "6-Button QoL / Classic / Custom",
        save: "Top 10 High Scores & Stage Select",
        blurb:
          "Team up as Adam, Axel, and Blaze across all 8 stages, call in the police cruiser rocket barrage, and chase both endings.",
      },
      jp: {
        title: "Bare Knuckle",
        year: "1991 · 1 to 2 Players",
        region: "Japan (Mega Drive)",
        statusLabel: "Playable in Mednafen",
        statusClass: "tag-slice",
        front: "media/covers/SOR1_JP.png",
        spine: "media/covers/SOR1_JP_spine.png",
        back: "media/covers/SOR1_back.png",
        timing: "60 Hz Full Speed",
        audio: "Studio Stream / Live FM Synth",
        display: "Smooth (No Flicker) / Original",
        pad: "6-Button QoL / Classic / Custom",
        save: "Separate Japanese High Scores",
        blurb:
          "Switch over to the original Japanese release with the Bare Knuckle title screen, Japanese script, and classic cover art.",
      },
    },
    sor2: {
      usa: {
        title: "Streets of Rage 2",
        year: "1992 · Co-Op & 1v1 Duel",
        region: "USA (Genesis)",
        statusLabel: "Playable Now",
        statusClass: "tag-live",
        front: "media/covers/SOR2.png",
        spine: "media/covers/SOR2_spine.png",
        back: "media/covers/SOR2_back.png",
        timing: "60 Hz Full Speed",
        audio: "Studio Stream / Live FM Synth",
        display: "Smooth (No Flicker) / Original",
        pad: "6-Button QoL / Classic / Custom",
        save: "Top 10 High Scores & Stage Select",
        blurb:
          "All 8 stages, two-player co-op, 1v1 Duel arenas, and 26 classic tracks ready to play straight from the shelf.",
      },
      jp: {
        title: "Bare Knuckle II",
        year: "1992 · Co-Op & 1v1 Duel",
        region: "Japan (Mega Drive)",
        statusLabel: "Playable Now",
        statusClass: "tag-live",
        front: "media/covers/SOR2_JP.png",
        spine: "media/covers/SOR2_JP_spine.png",
        back: "media/covers/SOR2_back.png",
        timing: "60 Hz Full Speed",
        audio: "Studio Stream / Live FM Synth",
        display: "Smooth (No Flicker) / Original",
        pad: "6-Button QoL / Classic / Custom",
        save: "Separate Japanese High Scores",
        blurb:
          "Play as Sammy with the original Japanese names, intro story, and fiery Bare Knuckle II cover right on the shelf.",
      },
      eu: {
        title: "Streets of Rage 2",
        year: "1992 · Co-Op & 1v1 Duel",
        region: "Europe (Mega Drive)",
        statusLabel: "Playable Now",
        statusClass: "tag-live",
        front: "media/covers/SOR2.png",
        spine: "media/covers/SOR2_spine.png",
        back: "media/covers/SOR2_back.png",
        timing: "60 Hz default / 50 Hz PAL option",
        audio: "Studio Stream / Live FM Synth",
        display: "Smooth (No Flicker) / Original",
        pad: "6-Button QoL / Classic / Custom",
        save: "Separate European High Scores",
        blurb:
          "Play the European release at full 60 Hz speed out of the box, or flip to 50 Hz PAL pacing anytime on the launch card.",
      },
    },
    sor3: {
      usa: {
        title: "Streets of Rage 3",
        year: "1994 · Branching Routes",
        region: "USA (Genesis)",
        statusLabel: "In Development",
        statusClass: "tag-next",
        front: "media/covers/SOR3.png",
        spine: "media/covers/SOR3_spine.png",
        back: "media/covers/SOR3_back.png",
        timing: "60 Hz Full Speed",
        audio: "Planned: Studio Stream / Live Synth",
        display: "Smooth (No Flicker) / Original",
        pad: "6-Button QoL / Classic / Custom",
        save: "Top 10 High Scores & Stage Select",
        blurb:
          "Planned next: sprints, dodge rolls, upgradable Blitz moves, 7 fighters including Zan, Roo, and Shiva, and 4 endings.",
      },
      jp: {
        title: "Bare Knuckle III",
        year: "1994 · Branching Routes",
        region: "Japan (Mega Drive)",
        statusLabel: "In Development",
        statusClass: "tag-next",
        front: "media/covers/SOR3_JP.png",
        spine: "media/covers/SOR3_JP_spine.png",
        back: "media/covers/SOR3_back.png",
        timing: "60 Hz Full Speed",
        audio: "Planned: Studio Stream / Live Synth",
        display: "Smooth (No Flicker) / Original",
        pad: "6-Button QoL / Classic / Custom",
        save: "Separate Japanese High Scores",
        blurb:
          "Uncensored Japanese edition with its fairer original difficulty balance, complete story scenes, original outfits, and Ash.",
      },
      eu: {
        title: "Streets of Rage 3",
        year: "1994 · Branching Routes",
        region: "Europe (Mega Drive)",
        statusLabel: "In Development",
        statusClass: "tag-next",
        front: "media/covers/SOR3.png",
        spine: "media/covers/SOR3_spine.png",
        back: "media/covers/SOR3_back.png",
        timing: "60 Hz default / 50 Hz PAL option",
        audio: "Planned: Studio Stream / Live Synth",
        display: "Smooth (No Flicker) / Original",
        pad: "6-Button QoL / Classic / Custom",
        save: "Separate European High Scores",
        blurb:
          "Planned European release running at smooth 60 Hz speed by default with an optional 50 Hz PAL speed toggle.",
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
        "Heavyweight wrecker built for throws. Grab a punk into a spinning backbreaker, atomic drop, or thunder tackle to clear the whole lane.",
    },
    axel: {
      name: "Axel Stone",
      note: "All-Rounder · Grand Upper",
      sprite: "media/fighters/fighter-axel.png",
      stats: { power: 2, tech: 3, speed: 2, jump: 1, stamina: 2 },
      blurb:
        "The balanced hero across all three games. Throw Dragon Wings and Grand Uppers cleanly in Smooth mode with zero flickering sprites.",
    },
    blaze: {
      name: "Blaze Fielding",
      note: "Balanced · Kikousho",
      sprite: "media/fighters/fighter-blaze.png",
      stats: { power: 2, tech: 2, speed: 2, jump: 2, stamina: 2 },
      blurb:
        "Quick combos, sharp suplex throws, and nimble footing across the whole trilogy.",
    },
    skate: {
      name: "Skate / Sammy",
      note: "Speed · Bare Knuckle II",
      sprite: "media/fighters/fighter-skate.png",
      stats: { power: 1, tech: 2, speed: 3, jump: 3, stamina: 1 },
      blurb:
        "Called Skate in the West and Sammy in Japan. Flip the edition switch to Japan on the launch card to restore his original nameplate.",
    },
  };

  const PAD_MAPS = {
    qol: {
      X: { title: "X button: Back Attack", desc: "Pulls off the spin-around back attack with one easy thumb press." },
      Y: { title: "Y button: Free to remap", desc: "Assign any move you like from the launch card's custom control setup." },
      Z: { title: "Z button: Free to remap", desc: "Save your favorite layout separately for Player 1 and Player 2." },
      A: { title: "A button: Special / Police Call", desc: "Fires your crowd-clearing special (and calls the police cruiser in SoR1)." },
      B: { title: "B button: Attack / Pick Up", desc: "Main combo punch, weapon swing, and item pickup button." },
      C: { title: "C button: Jump", desc: "Vertical jump, jump kick, and air control." },
      L: { title: "L trigger: Hold with R+Start to exit", desc: "Head straight back to the 3D box shelf from inside any game." },
      R: { title: "R trigger: Hold with L+Start to exit", desc: "Saves your scores and returns cleanly to the collection menu." },
    },
    classic: {
      X: { title: "X button: Special (mirrors A)", desc: "Matches the classic 3-button Genesis controller layout on your Saturn pad." },
      Y: { title: "Y button: Attack (mirrors B)", desc: "Duplicate punch button if you prefer the upper row." },
      Z: { title: "Z button: Jump (mirrors C)", desc: "Duplicate jump button if you prefer the upper row." },
      A: { title: "A button: Special / Police Call", desc: "Classic special attack button with no extra shortcuts." },
      B: { title: "B button: Attack / Pick Up", desc: "Classic attack button. Press B and C together for back attacks." },
      C: { title: "C button: Jump", desc: "Classic jump button." },
      L: { title: "L trigger: Hold with R+Start to exit", desc: "Hold L + R + Start anytime to jump back to the 3D shelf." },
      R: { title: "R trigger: Hold with L+Start to exit", desc: "Hold L + R + Start anytime to jump back to the 3D shelf." },
    },
  };

  // --- Interactive 3D Game Shelf ---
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
