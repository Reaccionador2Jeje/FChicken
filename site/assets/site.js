(() => {
  "use strict";
  const translations = {
    es: {
      menu:"Menú",home:"Inicio",editions:"Ediciones",downloads:"Descargas",kernel:"Kernel",docs:"Documentación",source:"Código fuente ↗",
      heroEyebrow:"PROYECTO DE SISTEMA INDEPENDIENTE",heroKicker:"SECUENCIA DE ARRANQUE 001 // HOLA, COMPUTADOR",heroTitle:"Tu hardware.<br><span>Tu sistema.</span>",
      heroLead:"FChicken es un proyecto de sistema operativo independiente construido alrededor de su propio kernel híbrido. Diseñado para explorar la computación a través de distintas generaciones de hardware.",
      explore:"Explorar ediciones",readSource:"Ver el código fuente ↗",heroNote:"DESARROLLO TEMPRANO · OBJETIVO ACTIVO: x86_64",
      projectLabel:"EL PROYECTO",projectTitle:"Un sistema.<br><span>Distintas máquinas.</span>",projectText:"FChicken no es una distribución Linux. Tiene su propio kernel, puertos de arquitectura y componentes de sistema. El objetivo es construir una familia coherente, desde PC modernos hasta plataformas retro y microcomputadoras seleccionadas.",
      ownKernel:"Su propio kernel",ownKernelText:"Un kernel híbrido desarrollado por el proyecto, con código específico por arquitectura y un núcleo portable.",kernelLink:"Explorar el kernel →",
      purposeEditions:"Ediciones especializadas",purposeText:"Perfiles para uso diario, servidores, equipos ligeros y experimentos retro.",editionsLink:"Conocer las ediciones →",
      openBuild:"Desarrollo abierto",openText:"Código fuente, instrucciones de compilación, notas y versiones se publican abiertamente.",docsLink:"Leer documentación →",
      statusLabel:"ESTADO DEL DESARROLLO",statusTitle:"Paso a paso.<br><span>Sin versiones ficticias.</span>",architecture:"Arquitectura activa",bootPath:"Arranque",phase:"Fase actual",kernelPhase:"Fundamentos del kernel",stableIso:"ISO estable pública",notReleased:"Aún no publicada",realDownloads:"Ver descargas reales →",
      followLabel:"SIGUE EL DESARROLLO",followTitle:"¿Quieres saber qué viene después?",followText:"Sigue el repositorio para ver cambios, compilaciones automatizadas y anuncios de versiones.",visitGithub:"Visitar GitHub ↗",footerLine:"Software independiente. Desarrollo abierto.",
      familyLabel:"LA FAMILIA FCHICKEN",editionsTitle:"Ediciones distintas.<br><span>Una base compartida.</span>",editionsIntro:"Son perfiles de sistema, no seis sistemas operativos terminados. Se compartirán componentes cuando el hardware y las limitaciones técnicas lo permitan.",
      firstTarget:"PRIMER OBJETIVO DE ESCRITORIO",planned:"PLANIFICADA",research:"INVESTIGACIÓN",
      classicText:"La edición general para PC de escritorio y portátiles: una base centrada en terminal, con un entorno gráfico previsto para más adelante.",classicOne:"Computación de uso diario",classicTwo:"Componentes de sistema compartidos",classicThree:"Objetivo de desarrollo x86_64",
      serverText:"Perfil orientado a servicios de red, máquinas virtuales y sistemas sin escritorio.",serverOne:"No requiere escritorio",serverTwo:"Administración de servicios",serverThree:"Herramientas de administración remota",
      liteText:"Perfil reducido para PC modestos y portátiles antiguos donde cada recurso importa.",liteOne:"Instalación compacta",liteTwo:"Servicios en segundo plano mínimos",liteThree:"Requisitos de hardware cuidadosos",
      retroText:"Línea de investigación para equipos antiguos seleccionados, con kernels y arranques específicos por máquina.",retroOne:"Exploración de x86 antiguo",retroTwo:"Puertos de arquitectura separados",retroThree:"Utilidades orientadas a retrocomputación",
      rescueText:"Entorno live de mantenimiento para diagnóstico, recuperación y reparación sin conexión.",rescueOne:"Entorno de arranque live",rescueTwo:"Diagnóstico de almacenamiento",rescueThree:"Herramientas de recuperación",
      microText:"Familia experimental para microcomputadoras limitadas y arquitecturas de procesador diferentes.",microOne:"Investigación Z80 y 6502",microTwo:"Compilaciones específicas por máquina",microThree:"Objetivos de hardware independientes",
      compatNote:"<strong>Compatibilidad:</strong> FChicken es un proyecto de sistema operativo independiente, no una distribución Linux. Z80, 6502 y x86 requieren implementaciones de arquitectura separadas; un kernel x86_64 no puede ejecutarse en esos procesadores.",
      releaseLabel:"VERSIONES OFICIALES",downloadTitle:"Descargas.<br><span>Solo cuando sean reales.</span>",downloadIntro:"Las compilaciones publicadas aparecerán aquí directamente desde GitHub Releases. Los artefactos de desarrollo nunca se mostrarán como versiones estables.",
      releaseFeed:"FUENTE DE VERSIONES",checking:"Comprobando versiones publicadas…",connecting:"Conectando con la fuente oficial de versiones de GitHub.",beforeInstall:"Antes de instalar",beforeInstallText:"Lee las notas de versión y los requisitos de hardware. Las compilaciones tempranas pueden estar incompletas; pruébalas en entornos controlados como QEMU.",
      buildYourself:"Compílalo tú mismo",buildText:"El repositorio incluye el Makefile y las instrucciones para compilar el objetivo x86_64 activo.",buildLink:"Leer instrucciones de compilación →",
      kernelLabel:"EL NÚCLEO",kernelTitle:"Un kernel<br><span>propio.</span>",kernelIntro:"FChicken se construye alrededor de un kernel desarrollado por el proyecto. Su objetivo activo es x86_64; otras familias de procesadores necesitan puertos dedicados.",
      architectureLabel:"ARQUITECTURA",kernelApproach:"Un núcleo portable.<br>Bordes específicos de hardware.",kernelApproachText:"El kernel separa los subsistemas independientes de la arquitectura del código de CPU, arranque y plataforma. Así se pueden desarrollar puertos futuros sin fingir que todas las máquinas son compatibles.",
      bootloader:"Arranque y entrada de plataforma",bootloaderText:"Ruta de arranque Limine, BIOS y UEFI en el objetivo activo.",memory:"Gestión de memoria",memoryText:"Gestión de memoria física, HHDM, paginación y fundamentos del heap del kernel.",
      interrupts:"Interrupciones y temporizadores",interruptsText:"Fundamentos de GDT, IDT, manejo de excepciones, PIC y PIT.",scheduler:"Planificador de tareas",schedulerText:"Planificador cooperativo round-robin inicial y fundamentos de ejecución.",
      shell:"Shell serial y VFS",shellText:"Interacción por línea de comandos y sistema de archivos virtual en desarrollo activo.",
      kernelCaution:"<strong>Estado de desarrollo:</strong> este kernel es experimental, no un sistema operativo listo para producción. El soporte de hardware y la integridad de los subsistemas son limitados.",
      docsLabel:"ZONA DE DESARROLLADORES",docsTitle:"Lee la documentación.<br><span>Construye el sistema.</span>",docsIntro:"Todo comienza en el repositorio. Estos enlaces apuntan a archivos y flujos de trabajo reales del proyecto.",
      sourceRepo:"Repositorio de código",sourceRepoText:"Código del kernel, historial, incidencias y ramas de desarrollo activas.",openGithub:"Abrir GitHub ↗",buildGuide:"Guía de compilación",buildGuideText:"Requisitos de herramientas, comandos de compilación y pruebas locales.",readReadme:"Leer README ↗",
      automation:"Automatización de compilación",automationText:"Flujos de GitHub Actions para validación y compilaciones repetibles.",viewWorkflows:"Ver workflows ↗",editionSpecs:"Especificaciones de ediciones",editionSpecsText:"Propósito y estado de desarrollo de cada perfil de sistema planificado.",exploreEditions:"Explorar ediciones →",
      kernelDesign:"Resumen del kernel",kernelDesignText:"Límites de arquitectura, subsistemas actuales y limitaciones de plataforma.",releaseArchive:"Archivo de versiones",releaseArchiveText:"Versiones publicadas y sus archivos de descarga adjuntos.",viewDownloads:"Ver descargas →",
      contributeNote:"¿Quieres contribuir? Primero lee el README del repositorio y abre una incidencia concreta antes de proponer cambios arquitectónicos grandes.",
      architectureDoc:"Arquitectura del sistema",architectureDocText:"Límites del kernel, capas del sistema y reglas para portar plataformas.",readArchitecture:"Leer arquitectura →",
      roadmapDoc:"Hoja de ruta",roadmapDocText:"Hitos desde la base del kernel hasta las ediciones y versiones.",readRoadmap:"Leer hoja de ruta →",
      hardwareDoc:"Matriz de hardware",hardwareDocText:"Estado de soporte conservador y requisitos para cada objetivo.",readHardware:"Leer matriz de hardware →",
      packagesDoc:"Propuesta del ecosistema de paquetes",packagesDocText:"Formato de paquetes propuesto, metadatos firmados y transacciones seguras.",readProposal:"Leer propuesta →",
      noReleases:"Todavía no hay versiones públicas.",noReleasesText:"FChicken sigue en desarrollo activo. Las descargas ISO oficiales aparecerán aquí cuando se publique una versión.",latestRelease:"Última versión",publishedReleases:"versiones publicadas",releaseLoaded:"La información se carga directamente desde el repositorio oficial de GitHub.",preRelease:"Versión preliminar",stableRelease:"Versión estable",noAssets:"No hay archivos descargables adjuntos.",noNotes:"No se proporcionaron notas de versión.",feedError:"No se pudo cargar la fuente de versiones.",feedErrorText:"Puedes revisar las etiquetas, el código fuente y los artefactos de compilación en GitHub.",openReleases:"Abrir GitHub Releases ↗"
    },
    en: {}
  };
  const english = {
    menu:"Menu",home:"Home",editions:"Editions",downloads:"Downloads",kernel:"Kernel",docs:"Documentation",source:"Source code ↗",
    heroEyebrow:"AN INDEPENDENT SYSTEM PROJECT",heroKicker:"BOOT SEQUENCE 001 // HELLO, COMPUTER",heroTitle:"Your hardware.<br><span>Your system.</span>",
    heroLead:"FChicken is an independent operating-system project built around its own hybrid kernel. Designed to explore computing across generations of hardware.",
    explore:"Explore editions",readSource:"Read the source ↗",heroNote:"EARLY DEVELOPMENT · ACTIVE TARGET: x86_64",
    projectLabel:"THE PROJECT",projectTitle:"One system.<br><span>Different machines.</span>",projectText:"FChicken is not a Linux distribution. It has its own kernel, architecture ports and system components. The goal is a coherent family of systems, from modern PCs to selected retro and microcomputer platforms.",
    ownKernel:"Its own kernel",ownKernelText:"A first-party hybrid kernel with architecture-specific code and a portable core.",kernelLink:"Explore the kernel →",
    purposeEditions:"Purpose-built editions",purposeText:"System profiles for everyday computing, servers, lightweight machines and retro experiments.",editionsLink:"Meet the editions →",
    openBuild:"Built in the open",openText:"Source code, build instructions, development notes and releases tracked publicly.",docsLink:"Read documentation →",
    statusLabel:"DEVELOPMENT STATUS",statusTitle:"Built step by step.<br><span>No pretend releases.</span>",architecture:"Active architecture",bootPath:"Boot path",phase:"Current phase",kernelPhase:"Kernel foundations",stableIso:"Public stable ISO",notReleased:"Not released",realDownloads:"Check real downloads →",
    followLabel:"FOLLOW DEVELOPMENT",followTitle:"Curious about what comes next?",followText:"Follow the repository for source changes, build workflows and release announcements.",visitGithub:"Visit GitHub ↗",footerLine:"Independent software. Open development.",
    familyLabel:"THE FCHICKEN FAMILY",editionsTitle:"Different editions.<br><span>One shared foundation.</span>",editionsIntro:"These are system profiles, not six finished operating systems. Components will be shared where hardware and technical constraints allow it.",
    firstTarget:"FIRST DESKTOP TARGET",planned:"PLANNED",research:"RESEARCH",
    classicText:"The main general-purpose edition for desktops and laptops: terminal-first foundations, with a graphical environment planned later.",classicOne:"Everyday computing",classicTwo:"Shared system components",classicThree:"x86_64 development target",
    serverText:"A server-oriented profile for network services, virtual machines and headless systems.",serverOne:"No desktop required",serverTwo:"Service management",serverThree:"Remote administration tools",
    liteText:"A reduced system profile for modest PCs and older laptops where resources matter.",liteOne:"Small installed footprint",liteTwo:"Minimal background services",liteThree:"Careful hardware requirements",
    retroText:"A research line for selected legacy computers, with machine-specific kernels and boot paths.",retroOne:"Legacy x86 exploration",retroTwo:"Separate architecture ports",retroThree:"Retro-focused utilities",
    rescueText:"A live maintenance environment for diagnostics, recovery and offline system repair.",rescueOne:"Live boot environment",rescueTwo:"Storage diagnostics",rescueThree:"Recovery utilities",
    microText:"An experimental family for constrained microcomputers and distinct processor architectures.",microOne:"Z80 and 6502 research",microTwo:"Machine-specific builds",microThree:"Independent hardware targets",
    compatNote:"<strong>Compatibility note:</strong> FChicken is an independent OS project, not a Linux distribution. Z80, 6502 and x86 systems need separate architecture implementations; an x86_64 kernel cannot run on those processors.",
    releaseLabel:"OFFICIAL RELEASES",downloadTitle:"Downloads.<br><span>Only when they're real.</span>",downloadIntro:"Published builds appear here directly from GitHub Releases. Development artifacts are never presented as stable releases.",
    releaseFeed:"RELEASE FEED",checking:"Checking published releases…",connecting:"Connecting to the official GitHub release feed.",beforeInstall:"Before installing",beforeInstallText:"Read release notes and hardware requirements. Early development builds may be incomplete; test them in controlled environments such as QEMU.",
    buildYourself:"Build it yourself",buildText:"The source repository includes the Makefile and build instructions for the active x86_64 target.",buildLink:"Read build instructions →",
    kernelLabel:"THE CORE",kernelTitle:"A kernel of<br><span>our own.</span>",kernelIntro:"FChicken is built around a first-party kernel. Its active development target is x86_64; other processor families require dedicated ports.",
    architectureLabel:"ARCHITECTURE",kernelApproach:"A portable core.<br>Hardware-specific edges.",kernelApproachText:"The kernel separates architecture-independent subsystems from CPU, boot and platform code. This makes future ports possible without pretending every machine is compatible.",
    bootloader:"Boot and platform entry",bootloaderText:"Limine boot path, BIOS and UEFI support on the active target.",memory:"Memory management",memoryText:"Physical memory management, HHDM, paging and kernel heap foundations.",
    interrupts:"Interrupts and timers",interruptsText:"GDT, IDT, exception handling, PIC and PIT foundations.",scheduler:"Task scheduling",schedulerText:"Early cooperative round-robin scheduler and execution foundations.",
    shell:"Serial shell and VFS",shellText:"Command-line interaction and virtual filesystem work in active development.",
    kernelCaution:"<strong>Development status:</strong> this is an experimental kernel, not a production-ready operating system. Hardware support and subsystem completeness are limited.",
    docsLabel:"DEVELOPER CORNER",docsTitle:"Read the docs.<br><span>Build the system.</span>",docsIntro:"Everything starts in the source repository. These links point to the actual project files and workflows.",
    sourceRepo:"Source repository",sourceRepoText:"Kernel code, project history, issues and active development branches.",openGithub:"Open GitHub ↗",buildGuide:"Build guide",buildGuideText:"Toolchain prerequisites, build commands and local testing guidance.",readReadme:"Read README ↗",
    automation:"Build automation",automationText:"GitHub Actions workflows for repeatable validation and build jobs.",viewWorkflows:"View workflows ↗",editionSpecs:"Edition specifications",editionSpecsText:"The purpose and development status of each planned system profile.",exploreEditions:"Explore editions →",
    kernelDesign:"Kernel overview",kernelDesignText:"Architecture boundaries, current subsystems and platform limitations.",releaseArchive:"Release archive",releaseArchiveText:"Published versions and their real attached download assets.",viewDownloads:"View downloads →",
    contributeNote:"Want to contribute? Start by reading the repository README and opening a focused issue before making large architectural changes.",
    architectureDoc:"System architecture",architectureDocText:"Kernel boundaries, system layers and platform-porting rules.",readArchitecture:"Read architecture →",
    roadmapDoc:"Development roadmap",roadmapDocText:"Milestones from the kernel baseline to editions and releases.",readRoadmap:"Read roadmap →",
    hardwareDoc:"Hardware matrix",hardwareDocText:"Conservative support status and requirements for each target.",readHardware:"Read hardware matrix →",
    packagesDoc:"Package ecosystem proposal",packagesDocText:"A proposed package format, signed repository metadata and safe transactions.",readProposal:"Read proposal →",
    noReleases:"No public releases yet.",noReleasesText:"FChicken is still in active development. Official ISO downloads will appear here when a release is published.",latestRelease:"Latest release",publishedReleases:"published releases",releaseLoaded:"Release information is loaded directly from the official GitHub repository.",preRelease:"Pre-release",stableRelease:"Stable release",noAssets:"No downloadable assets attached.",noNotes:"No release notes provided.",feedError:"Release feed could not be loaded.",feedErrorText:"You can still inspect tags, source code and build artifacts on GitHub.",openReleases:"Open GitHub Releases ↗"
  };
  translations.en = english;
  const getLanguage = () => {
    const saved = localStorage.getItem("fchicken-language");
    if (saved === "es" || saved === "en") return saved;
    return navigator.language && navigator.language.toLowerCase().startsWith("es") ? "es" : "en";
  };
  let language = getLanguage();
  let currentReleases = [];
  let currentReleaseCount = 0;
  const t = (key) => (translations[language] && translations[language][key]) || english[key] || key;
  function applyLanguage(next) {
    language = next;
    localStorage.setItem("fchicken-language", language);
    document.documentElement.lang = language;
    document.querySelectorAll("[data-i18n]").forEach((node) => {
      const value = t(node.dataset.i18n);
      if (value) node.innerHTML = value;
    });
    document.querySelectorAll("[data-language-toggle]").forEach((button) => {
      button.textContent = language === "en" ? "ES" : "EN";
      button.setAttribute("aria-label", language === "en" ? "Cambiar idioma a español" : "Switch language to English");
      button.setAttribute("aria-pressed", String(language === "es"));
    });
    document.title = document.title.replace(/^(Inicio|Home|Ediciones|Editions|Descargas|Downloads|Kernel|Documentación|Documentation)/, language === "es" ? "FChicken" : "FChicken");
    const heading = document.querySelector("#release-heading");
    if (heading && heading.dataset.releaseState) renderReleaseState(heading.dataset.releaseState, currentReleaseCount);
    if (currentReleases.length) renderReleaseCards();
  }
  document.querySelectorAll("[data-language-toggle]").forEach((button) => button.addEventListener("click", () => applyLanguage(language === "en" ? "es" : "en")));
  const toggle = document.querySelector(".menu-toggle");
  const nav = document.querySelector("#site-nav");
  if (toggle && nav) toggle.addEventListener("click", () => {
    const open = toggle.getAttribute("aria-expanded") !== "true";
    toggle.setAttribute("aria-expanded", String(open));
    nav.classList.toggle("is-open", open);
  });
  const year = document.querySelector("[data-year]");
  if (year) year.textContent = String(new Date().getFullYear());
  applyLanguage(language);

  const heading = document.querySelector("#release-heading");
  const message = document.querySelector("#release-message");
  const list = document.querySelector("#release-list");
  if (!heading || !message || !list) return;
  function renderReleaseState(state, count) {
    heading.dataset.releaseState = state;
    if (typeof count === "number") currentReleaseCount = count;
    if (state === "empty") { heading.textContent=t("noReleases"); message.textContent=t("noReleasesText"); }
    if (state === "loading") { heading.textContent=t("checking"); message.textContent=t("connecting"); }
    if (state === "error") { heading.textContent=t("feedError"); message.textContent=t("feedErrorText"); list.innerHTML='<a class="button button-quiet" href="https://github.com/Reaccionador2Jeje/FChicken/releases">'+t("openReleases")+'</a>'; }
    if (state === "loaded") { heading.textContent=count === 1?t("latestRelease"):count+" "+t("publishedReleases"); message.textContent=t("releaseLoaded"); }
  }
  const escapeHTML = (value) => String(value).replace(/[&<>"']/g, (c) => ({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;","'":"&#39;"}[c]));
  renderReleaseState("loading");
  function renderReleaseCards() {
    list.innerHTML = currentReleases.map((release) => {
      const assets = (release.assets || []).map((asset) => '<a href="'+escapeHTML(asset.browser_download_url)+'" rel="noopener">'+escapeHTML(asset.name)+' · '+(asset.size/1048576).toFixed(1)+' MB</a>').join("");
      const notes = release.body ? escapeHTML(release.body).replace(/\r?\n/g,"<br>") : t("noNotes");
      const date = release.published_at ? new Date(release.published_at).toLocaleDateString(language === "es" ? "es-CL" : "en-US") : "";
      return '<article class="release-card"><div class="edition-top"><span class="pill">'+(release.prerelease?t("preRelease"):t("stableRelease"))+'</span><time class="small muted">'+date+'</time></div><h3>'+escapeHTML(release.name || release.tag_name)+'</h3><p>'+notes+'</p><div class="release-assets">'+(assets || '<span class="muted small">'+t("noAssets")+'</span>')+'</div></article>';
    }).join("");
  }
  fetch("https://api.github.com/repos/Reaccionador2Jeje/FChicken/releases", {headers:{Accept:"application/vnd.github+json"}})
    .then((response) => { if (!response.ok) throw new Error("release feed unavailable"); return response.json(); })
    .then((releases) => {
      currentReleases = releases.filter((release) => !release.draft);
      if (!currentReleases.length) { renderReleaseState("empty"); return; }
      renderReleaseState("loaded", currentReleases.length);
      renderReleaseCards();
    })
    .catch(() => renderReleaseState("error"));
})();