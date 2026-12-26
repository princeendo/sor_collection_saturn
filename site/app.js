(() => {
  const EDITIONS = {
    sor1: {
      usa: {
        title: "Streets of Rage",
        year: "1991 · SOR1.BIN",
        region: "USA ($A0)",
        statusLabel: "Native Slice Running (M3)",
        statusClass: "tag-slice",
        front: "media/covers/SOR1.png",
        spine: "media/covers/SOR1_spine.png",
        back: "media/covers/SOR1_back.png",
        timing: "60 Hz NTSC",
        audio: "Streamed 32 kHz ADPCM (Synth in M3.3)",
        display: "Smooth Saturn / Original Limits",
        pad: "6-Btn QoL (X = B+C) / Classic / Custom",
        save: "SOR_COLL_01 (Scores + Stage Unlocks)",
        blurb:
          "Axel, Blaze & Adam hit the streets with zero CD seeks during play: all four .PAK archives load at boot!",
      },
      jp: {
        title: "Bare Knuckle",
        year: "1991 · SOR1.BIN",
        region: "JAPAN ($20)",
        statusLabel: "Native Slice Running (M3)",
        statusClass: "tag-slice",
        front: "media/covers/SOR1_JP.png",
        spine: "media/covers/SOR1_JP_spine.png",
        back: "media/covers/SOR1_back.png",
        timing: "60 Hz NTSC",
        audio: "Streamed 32 kHz ADPCM (Synth in M3.3)",
        display: "Smooth Saturn / Original Limits",
        pad: "6-Btn QoL (X = B+C) / Classic / Custom",
        save: "SOR_COLL_01 (Scores + Stage Unlocks)",
        blurb:
          "Japanese title screen & script built straight from the World cartridge via version byte $20.",
      },
    },
    sor2: {
      usa: {
        title: "Streets of Rage 2",
        year: "1992 · SOR2.BIN",
        region: "USA ($A0)",
        statusLabel: "Complete in Emulator · M2.3",
        statusClass: "tag-live",
        front: "media/covers/SOR2.png",
        spine: "media/covers/SOR2_spine.png",
        back: "media/covers/SOR2_back.png",
        timing: "60 Hz NTSC",
        audio: "Streamed + Live SFX / Synthesized FM",
        display: "Smooth Saturn / Original Limits",
        pad: "6-Btn QoL (X = B+C) / Classic / Custom",
        save: "SOR_COLL_01 (Scores + Stage 2-8 Select)",
        blurb:
          "All 8 stages, 2-player co-op & Duel, live FM/PSG effects, gapless Yuzo Koshiro music, and hardware sign-off kit staged!",
      },
      jp: {
        title: "Bare Knuckle II",
        year: "1992 · SOR2.BIN",
        region: "JAPAN ($20)",
        statusLabel: "Complete in Emulator · M2.3",
        statusClass: "tag-live",
        front: "media/covers/SOR2_JP.png",
        spine: "media/covers/SOR2_JP_spine.png",
        back: "media/covers/SOR2_back.png",
        timing: "60 Hz NTSC",
        audio: "Streamed + Live SFX / Synthesized FM",
        display: "Smooth Saturn / Original Limits",
        pad: "6-Btn QoL (X = B+C) / Classic / Custom",
        save: "SOR_COLL_01 (Independent JP High Scores)",
        blurb:
          "Play as Sammy, see the uncensored Japanese sprites & text, and flip straight to the Bare Knuckle II clamshell cover!",
      },
      eu: {
        title: "Streets of Rage 2",
        year: "1992 · SOR2.BIN",
        region: "EUROPE ($E0)",
        statusLabel: "Complete in Emulator · M2.3",
        statusClass: "tag-live",
        front: "media/covers/SOR2.png",
        spine: "media/covers/SOR2_spine.png",
        back: "media/covers/SOR2_back.png",
        timing: "60 Hz Default / 50 Hz Pacing Option",
        audio: "Streamed + Live SFX / Synthesized FM",
        display: "Smooth Saturn / Original Limits",
        pad: "6-Btn QoL (X = B+C) / Classic / Custom",
        save: "SOR_COLL_01 (Independent EU High Scores)",
        blurb:
          "European edition running full-speed 60 Hz by default — with an optional 50 Hz pacing toggle right on the launch card.",
      },
    },
    sor3: {
      usa: {
        title: "Streets of Rage 3",
        year: "1994 · SOR3.BIN",
        region: "USA ($A0)",
        statusLabel: "Incoming · Milestone M4",
        statusClass: "tag-next",
        front: "media/covers/SOR3.png",
        spine: "media/covers/SOR3_spine.png",
        back: "media/covers/SOR3_back.png",
        timing: "60 Hz NTSC",
        audio: "Planned: Streamed .ADP + Native Z80 Synth",
        display: "Smooth Saturn / Original Limits",
        pad: "6-Btn QoL / Classic / Custom",
        save: "SOR_COLL_01 (Branching Progress + Scores)",
        blurb:
          "7 playable & unlockable fighters (Axel, Blaze, Skate, Zan, Roo, Shiva, Ash), dash/roll, blitz upgrades & 4 endings.",
      },
      jp: {
        title: "Bare Knuckle III",
        year: "1994 · SOR3.BIN",
        region: "JAPAN ($20)",
        statusLabel: "Incoming · Milestone M4",
        statusClass: "tag-next",
        front: "media/covers/SOR3_JP.png",
        spine: "media/covers/SOR3_JP_spine.png",
        back: "media/covers/SOR3_back.png",
        timing: "60 Hz NTSC",
        audio: "Planned: Streamed .ADP + Native Z80 Synth",
        display: "Smooth Saturn / Original Limits",
        pad: "6-Btn QoL / Classic / Custom",
        save: "SOR_COLL_01 (Independent JP High Scores)",
        blurb:
          "Target M4 blueprint brings the original Japanese balance, cut storyline & Ash straight alongside Western SoR3!",
      },
      eu: {
        title: "Streets of Rage 3",
        year: "1994 · SOR3.BIN",
        region: "EUROPE ($E0)",
        statusLabel: "Incoming · Milestone M4",
        statusClass: "tag-next",
        front: "media/covers/SOR3.png",
        spine: "media/covers/SOR3_spine.png",
        back: "media/covers/SOR3_back.png",
        timing: "60 Hz Default / 50 Hz Speed Option",
        audio: "Planned: Streamed .ADP + Native Z80 Synth",
        display: "Smooth Saturn / Original Limits",
        pad: "6-Btn QoL / Classic / Custom",
        save: "SOR_COLL_01 (Independent EU High Scores)",
        blurb:
          "Planned European build support with balanced 60 Hz playback or authentic 50 Hz pacing toggle.",
      },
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
      btn.style.opacity = available ? "1" : "0.4";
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
