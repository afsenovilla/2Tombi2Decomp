package io.github.tomba2.port;

import android.content.SharedPreferences;

import java.util.HashMap;
import java.util.Locale;
import java.util.Map;

/** The launcher's words (the PC launcher's, tools/port_launcher.py) and the language chosen in it. */
final class Text {
    static final String[] LANGS = {"en", "es"}, LANG_NAMES = {"English", "Español"};
    private static final Map<String, String[]> T = new HashMap<>();
    private static void t(String k, String en, String es) { T.put(k, new String[]{en, es}); }

    static int lang(SharedPreferences p) {
        String l = p.getString("language", Locale.getDefault().getLanguage());
        return "es".equals(l) ? 1 : 0;
    }
    static String get(int lang, String k, Object... args) {
        String[] v = T.get(k);
        String s = v == null ? k : v[lang];
        for (int i = 0; i < args.length; i++) s = s.replace("{" + i + "}", String.valueOf(args[i]));
        return s;
    }

    static {
        t("nav.play", "Play", "Jugar"); t("nav.gfx", "Graphics", "Gráficos"); t("nav.controls", "Controls", "Controles");
        t("nav.debug", "Extras", "Extras"); t("nav.log", "Log", "Registro");
        t("help.play", "Pick your disc and press Play.", "Elige tu disco y pulsa Jugar.");
        t("help.gfx", "The shape of the picture and how it looks.", "La forma de la imagen y cómo se ve.");
        t("help.controls", "Touch controls, or the buttons of your controller.", "Controles táctiles, o los botones de tu mando.");
        t("help.debug", "Cheats, your saved games, the debug menu and options for tests.", "Trucos, tus partidas guardadas, el menú de depuración y opciones para pruebas.");
        t("help.log", "What the game said the last time. Send it if something goes wrong.", "Lo que dijo el juego la última vez. Envíalo si algo falla.");
        t("c.disc", "Your game", "Tu juego");
        t("l.disc", "Your own disc image of Tomba! 2, USA (SCUS-94454) or Spanish (SCES-02687), or of its Japanese demo (PAPX-90096): .bin, .img, .iso or .chd, or a .zip or .7z with it. It is copied into the app (about 400 MB). With a .bin / .cue, pick the .bin; an .iso has no music or voices.",
                "La imagen de tu propio disco de Tombi! 2, español (SCES-02687) o USA (SCUS-94454), o de su demo japonesa (PAPX-90096): .bin, .img, .iso o .chd, o un .zip o .7z que la tenga. Se copia dentro de la app (unos 400 MB). Con .bin / .cue, elige el .bin; un .iso no tiene música ni voces.");
        t("b.disc", "Pick the disc…", "Elegir el disco…"); t("b.disc2", "Another disc…", "Otro disco…"); t("b.cancel", "Cancel", "Cancelar");
        t("b.play", "Play", "Jugar");
        t("s.nodisc", "Pick your disc image.", "Elige la imagen de tu disco."); t("s.checking", "Checking the disc…", "Comprobando el disco…");
        t("s.copying", "Copying the disc… {0} %", "Copiando el disco… {0} %"); t("s.copyingmb", "Copying the disc… {0} MB", "Copiando el disco… {0} MB");
        t("s.cancelled", "Cancelled.", "Cancelado.");
        t("s.0", "{1} ({0}), verified.", "{1} ({0}), verificado.");
        t("s.1", "{1} ({0}), verified. This image has no music or voices: use a .bin to hear them.",
                "{1} ({0}), verificado. Esta imagen no tiene música ni voces: usa un .bin para oírlas.");
        t("s.2", "This disc is {0}. The port runs Tomba! 2 USA (SCUS-94454), the Spanish Tombi! 2 (SCES-02687) and the Japanese demo (PAPX-90096).", "Este disco es {0}. El port funciona con el Tombi! 2 español (SCES-02687), con Tomba! 2 USA (SCUS-94454) y con la demo japonesa (PAPX-90096).");
        t("s.editdemo", "The Japanese demo saves no games. To edit a saved game, pick the disc of the whole game first.",
                "La demo japonesa no guarda partidas. Para editar una partida guardada, elige antes el disco del juego completo.");
        t("s.3", "{0}, but its MAIN.EXE is damaged or from another game: the port cannot run it.",
                "Es {0}, pero su MAIN.EXE está dañado o es de otro juego: el port no puede usarlo.");
        t("s.5", "Tomba! 2 USA (SCUS-94454), edited: the changes made to the disc are used.",
                "Tomba! 2 USA (SCUS-94454), modificado: se usan los cambios hechos en el disco.");
        t("s.4", "Not a PlayStation disc image: {0}", "No es una imagen de disco de PlayStation: {0}");
        t("s.cue", "That is the .cue: pick the .bin next to it.", "Eso es el .cue: elige el .bin que está a su lado.");
        t("s.nozip", "There is no disc image (.bin, .img, .iso or .chd) in that file.", "En ese archivo no hay ninguna imagen de disco (.bin, .img, .iso o .chd).");
        t("s.packed", "The app cannot open this kind of archive: unpack it first, or use .zip, .7z or .chd.", "La app no abre este tipo de archivo comprimido: descomprímelo antes, o usa .zip, .7z o .chd.");
        t("s.unpacking", "Unpacking the disc… {0} %", "Descomprimiendo el disco… {0} %"); t("s.unpackerr", "The disc could not be unpacked: {0}", "No se pudo descomprimir el disco: {0}");
        t("off", "Off", "No"); t("c.rumble", "Vibration", "Vibración");
        t("l.rumble", "The controller vibrates, or the phone if you play by touch. The game has its own option too.", "Vibra el mando, o el móvil si juegas con los botones táctiles. El juego tiene además su propia opción.");
        t("s.space", "Not enough room: {0} MB more are needed.", "No hay sitio: faltan {0} MB.");
        t("s.copyerr", "The file could not be copied: {0}", "No se pudo copiar el archivo: {0}");
        t("s.ended", "The game was closed.", "El juego se ha cerrado."); t("s.running", "The game is still open.", "El juego sigue abierto.");
        t("s.stopped", "The game stopped with an error: {0}", "El juego se paró con un error: {0}"); t("s.nolog", "no message in the log", "sin mensaje en el registro");
        t("c.cards", "Saved games", "Partidas guardadas");
        t("l.cards", "To save, just save inside the game: there is nothing to set up. This is only for bringing saves from an emulator or the PC port, taking a copy out, or changing them (two memory cards, 128 KB files).",
                "Para guardar, guarda dentro del juego y ya está: no hay que preparar nada. Esto es solo para traer partidas de un emulador o del port de PC, sacar una copia o cambiarlas (dos tarjetas de memoria, archivos de 128 KB).");
        t("l.card", "Card {0}", "Tarjeta {0}"); t("card.none", "no saved games yet", "aún sin partidas"); t("card.has", "last saved {0}", "guardada el {0}");
        t("b.import", "Import…", "Importar…"); t("b.export", "Export…", "Exportar…");
        t("s.badcard", "Not a memory card file (.mcd, .mcr, .mc, .srm or .gme of one 128 KB card).", "No es un archivo de tarjeta de memoria (.mcd, .mcr, .mc, .srm o .gme de una tarjeta de 128 KB).");
        t("q.replace", "Replace memory card {0}? The current one is kept as a copy.", "¿Sustituir la tarjeta de memoria {0}? La actual se guarda como copia.");
        t("s.imported", "Memory card {0} imported.", "Tarjeta de memoria {0} importada."); t("s.exported", "Memory card {0} exported.", "Tarjeta de memoria {0} exportada.");
        t("l.version", "You have version {0}.", "Tienes la versión {0}.");
        t("s.newver", "Version {0} is out: get it", "Ha salido la versión {0}: descargarla");
        t("yes", "Yes", "Sí"); t("no", "No", "No"); t("ok", "OK", "Vale");
        t("c.shape", "Shape", "Forma"); t("shape.auto", "My screen's", "La de mi pantalla");
        t("l.shapehint", "A wider picture shows more of the scene on both sides; nothing is stretched. The menus and the videos stay 4:3.",
                "Con una imagen más ancha se ve más escenario por los lados, sin estirar nada. Los menús y los vídeos siguen en 4:3.");
        t("c.filter", "Filter", "Filtro"); t("f.sharp", "Sharp", "Nítido"); t("f.smooth", "Smooth", "Suave"); t("f.scanlines", "Scan lines", "Líneas de tele");
        t("f.aperture", "Colour grille", "Rejilla de color"); t("f.tv", "Old TV", "Tele antigua");
        t("c.res", "Resolution", "Resolución");
        t("l.reshint", "The 3D is drawn in more detail: 4x is 960 lines. It needs a fast phone and more battery: if yours cannot keep up, the game lowers it by itself.",
                "El 3D se dibuja con más detalle: 4x son 960 líneas. Necesita un móvil rápido y gasta más batería: si el tuyo no llega, el juego la baja solo.");
        t("c.rewind", "Rewind", "Rebobinar"); t("on", "On", "Sí");
        t("l.rewindhint", "Go back in time while you hold a button: on the screen, or on the controller. About a minute at most. What you have saved on the memory card stays saved.",
                "Vuelve atrás en el tiempo mientras mantienes un botón, en la pantalla o en el mando. Un minuto como mucho. Lo que hayas guardado en la tarjeta de memoria sigue guardado.");
        t("c.touch", "Touch controls", "Controles táctiles"); t("touch.auto", "Without a controller", "Sin mando"); t("touch.on", "Always", "Siempre"); t("touch.off", "Never", "Nunca");
        t("l.style", "Style", "Estilo"); t("style.0", "Grey", "Grises"); t("style.1", "Outline", "Contorno"); t("style.2", "Parchment", "Pergamino"); t("style.3", "Round", "Redondo");
        t("l.alpha", "Opacity", "Opacidad"); t("l.size", "Size", "Tamaño"); t("b.move", "Move them…", "Moverlos…");
        t("c.pad", "Controller", "Mando");
        t("l.pad", "Any Android controller works, also the buttons of a handheld. To change a button, touch it here and press the new one on the controller.",
                "Funciona cualquier mando de Android, también los botones de una consola portátil. Para cambiar un botón, tócalo aquí y pulsa el nuevo en el mando.");
        t("press", "Press a button…", "Pulsa un botón…"); t("b.restore", "Restore defaults", "Valores por defecto");
        t("c.debug", "Debug menu", "Menú de depuración"); t("l.debug", "Enable the debug menu", "Activar el menú de depuración");
        t("l.debughint", "In the game, Select + L1 + R1 opens it: walk through walls, fly, infinite vitality, maximum AP, warp to any area, position overlay and game speed. A warp skips the story, so an area may not behave as in a real playthrough: do not save over a good game.",
                "En el juego se abre con Select + L1 + R1: atravesar paredes, volar, vitalidad infinita, AP al máximo, ir a cualquier zona, posición en pantalla y velocidad del juego. Ir a una zona se salta la historia, así que puede no comportarse como en una partida real: no guardes encima de una partida buena.");
        t("c.cheats", "Cheats", "Trucos"); t("l.cheat_hp", "Vitality never goes down", "La vitalidad nunca baja"); t("l.cheat_ap", "Maximum AP (9,999,999)", "AP al máximo (9.999.999)");
        t("l.cheat_robe", "Endless power for the Evil Pig Robes", "Poder sin fin para los trajes de los cerdos malvados"); t("l.cheat_jump", "Jump again in the air", "Volver a saltar en el aire");
        t("l.noclip", "Walk through walls", "Atravesar paredes");
        t("l.cheathint", "They work from the moment you play. What they change goes into your save if you save the game.", "Funcionan desde que empiezas a jugar. Lo que cambian se queda en tu partida si la guardas.");
        t("c.fps60", "60 pictures a second (experimental)", "60 imágenes por segundo (experimental)");
        t("l.fps60hint", "The game draws 30; the port works out one more between every two, so everything moves smoothly. The game's speed does not change. Now and then something may flicker, and it needs a faster device; if yours cannot keep up, it goes off by itself.",
                "El juego dibuja 30; el port calcula una más entre cada dos, y todo se mueve más suave. La velocidad del juego no cambia. De vez en cuando algo puede parpadear, y necesita un aparato más rápido; si el tuyo no llega, se quita solo.");
        t("b.edit", "Edit…", "Editar…"); t("e.save", "Save {0} · {1} · {2} AP", "Partida {0} · {1} · {2} AP"); t("e.tomba", "Tomba", "Tomba"); t("e.items", "Items", "Objetos"); t("e.events", "Events", "Eventos");
        t("e.hint", "The card as it was is kept beside the new one. Giving yourself items or events of the story may leave the game stuck: be careful with those.",
                "La tarjeta anterior se guarda al lado de la nueva. Si te das objetos o eventos de la historia, la partida puede quedarse atascada: cuidado con esos.");
        t("e.write", "Save changes", "Guardar cambios"); t("e.leave", "Leave without saving the changes?", "¿Salir sin guardar los cambios?"); t("e.ap", "AP", "AP"); t("e.vitality", "Maximum vitality", "Vitalidad máxima");
        t("e.state0", "Not started", "Sin empezar"); t("e.state1", "Started", "Empezado"); t("e.state2", "Done", "Completado");
        t("s.nosaves", "There are no saved games of Tomba! 2 on this card.", "No hay partidas de Tomba! 2 en esta tarjeta.");
        t("c.shaders", "RetroArch shaders", "Shaders de RetroArch");
        t("l.shaders", "Looks for the whole picture, from a clean smoothing to a complete TV tube. With one on, the filter above is not used.", "Cambian el aspecto de toda la imagen, desde un suavizado limpio hasta un tubo de tele completo. Con uno puesto no se usa el filtro de arriba.");
        t("b.shpick", "Choose…", "Elegir…");
        t("b.shdl", "Download the shaders (26 MB)", "Descargar los shaders (26 MB)");
        t("b.shredl", "Download again", "Volver a descargar");
        t("b.hari", "Add Hari's for 1080p", "Añadir los de Hari para 1080p");
        t("s.shdl", "Downloading the shaders… {0}", "Descargando los shaders… {0}");
        t("s.shfail", "They could not be downloaded: {0}", "No se han podido descargar: {0}");
        t("l.shfav", "Favourite", "Favorito");
        t("l.shfavs", "Favourites", "Favoritos");
        t("l.shcur", "Recommended", "Recomendados");
        t("l.shall", "All", "Todos");
        t("l.shnoparams", "This shader has no settings.", "Este shader no tiene ajustes.");
        t("l.shbusy", "Making the preview from your game…", "Haciendo la vista previa con tu juego…");
        t("l.shprevfail", "This shader does not work here.", "Este shader no funciona aquí.");
        t("sh.off", "None", "Ninguno");
        t("shd.off", "The picture without a shader.", "La imagen sin shader.");
        t("shd.any", "From libretro's collection.", "De la colección de libretro.");
        t("shd.pixel_aa", "Sharp pixels without jagged edges.", "Píxeles nítidos sin dientes de sierra.");
        t("shd.bandlimit", "Smoothed pixels that do not shimmer in motion.", "Píxeles suavizados, sin parpadeo al moverse.");
        t("shd.crt_1tap", "Light CRT: simple scan lines.", "CRT ligero: líneas de barrido simples.");
        t("shd.zfast", "Light CRT with a curved screen, as through S-Video.", "CRT ligero con la pantalla curva, como por S-Video.");
        t("shd.blurpi", "Soft CRT, made for modest computers.", "CRT suave, pensado para equipos modestos.");
        t("shd.consumer", "Home TV, with mask and curved screen. Heavy.", "Tele de casa, con máscara y pantalla curva. Pesado.");
        t("shd.royale", "The most complete CRT. Very heavy: good graphics cards only.", "El CRT más completo. Muy pesado: solo para buenas tarjetas gráficas.");
        t("shd.royale_pal", "crt-royale fed a PAL TV signal, with its colour bleed. Very heavy.", "crt-royale con la señal de una tele PAL y su sangrado de color. Muy pesado.");
        t("shd.hari_ag", "Colour stripes and fine scan lines, as on a Trinitron. For 1080p screens. Heavy.", "Bandas de color y líneas de barrido finas, como en un Trinitron. Para pantallas 1080p. Pesado.");
        t("shd.hari_slot", "Slot mask of a home TV, with scan lines. For 1080p screens. Heavy.", "Máscara de ranuras de una tele de casa, con líneas de barrido. Para pantallas 1080p. Pesado.");
        t("shd.hari_ntsc", "The softness and colour bleed of a composite video cable. For 1080p screens. Heavy.", "La suavidad y el sangrado de color de un cable de vídeo compuesto. Para pantallas 1080p. Pesado.");
        t("shd.hari_4x", "For a resolution of 4x: it keeps the sharper 3D and adds only the mask, no scan lines. Heavy.", "Para una resolución de 4x: conserva la nitidez del 3D y solo añade la máscara, sin líneas de barrido. Pesado.");
        t("c.textures", "HD textures", "Texturas HD");
        t("l.texuse", "Use a texture pack", "Usar un pack de texturas");
        t("l.texdump", "Save the game's textures while I play", "Guardar las texturas del juego mientras juego");
        t("l.shunfav", "Not a favourite", "Quitar de favoritos");
        t("l.shnostill", "Play for a moment to see previews with your game here.", "Juega un momento para ver aquí la vista previa con tu juego.");
        t("l.shhint", "They are the free ones of libretro and RetroArch; they are not part of this app, so they are downloaded once. They need a good phone: if the game slows down, try a lighter one.", "Son los libres de libretro y RetroArch; no forman parte de esta app, así que se descargan una vez. Necesitan un buen móvil: si el juego va lento, prueba uno más ligero.");
        t("s.shok", "Shaders ready.", "Shaders listos.");
        t("e.search", "Search…", "Buscar…");
        t("l.textures", "Pictures made by somebody that take the place of the game's: a .zip with them. The port brings none.", "Imágenes hechas por alguien que sustituyen a las del juego: un .zip con ellas. El port no trae ninguna.");
        t("b.tex", "Pick a pack (.zip)…", "Elegir un pack (.zip)…");
        t("b.tex2", "Another pack (.zip)…", "Otro pack (.zip)…");
        t("s.tex", "{0} pictures…", "{0} imágenes…");
        t("s.texnone", "There are no PNG pictures in that .zip.", "En ese .zip no hay imágenes PNG.");
        t("s.texok", "Texture pack ready: {0} pictures.", "Pack de texturas listo: {0} imágenes.");
        t("s.texsaved", "{0} textures saved.", "{0} texturas guardadas.");
        t("b.texsave", "Save them as .zip…", "Sacarlas en un .zip…");
        t("l.texdumphint", "To make a pack: each one is kept as a PNG when it appears in the game. Repaint them at 2x, 4x or 8x with the same names.", "Para hacer un pack: cada una se guarda como PNG cuando sale en el juego. Repíntalas a 2x, 4x u 8x con los mismos nombres.");
        t("c.adv", "Additional options", "Opciones adicionales"); t("l.adv", "Options of the game program, for tests.", "Opciones del programa del juego, para pruebas.");
        t("c.log", "Last lines of the log", "Últimas líneas del registro"); t("b.copylog", "Copy summary", "Copiar resumen"); t("b.savelog", "Save .txt…", "Guardar .txt…"); t("b.share", "Share .txt…", "Compartir .txt…");
        t("s.copied", "Summary copied.", "Resumen copiado."); t("s.logsaved", "Log saved.", "Registro guardado.");
        t("l.loghint", "The .txt is the whole log. The summary fits in one chat message.", "El .txt lleva el registro entero. El resumen cabe en un mensaje de chat.");
        t("btn.up", "Up", "Arriba"); t("btn.down", "Down", "Abajo"); t("btn.left", "Left", "Izquierda"); t("btn.right", "Right", "Derecha"); t("btn.cross", "Cross", "Cruz");
        t("btn.circle", "Circle", "Círculo"); t("btn.square", "Square", "Cuadrado"); t("btn.triangle", "Triangle", "Triángulo"); t("btn.start", "Start", "Start"); t("btn.select", "Select", "Select");
        t("btn.turbo", "Fast forward (hold)", "Avance rápido (mantener)"); t("btn.rewind", "Rewind (hold)", "Rebobinar (mantener)"); t("btn.l1", "L1", "L1"); t("btn.r1", "R1", "R1"); t("btn.l2", "L2", "L2"); t("btn.r2", "R2", "R2");
        t("q.quit", "Back to the launcher?", "¿Volver al launcher?"); t("q.quit2", "The game is not saved.", "La partida no se guarda.");
        t("edit.hint", "Drag the controls to where you want them", "Arrastra los controles a donde los quieras"); t("edit.reset", "Reset", "Restablecer"); t("edit.done", "Done", "Hecho");
    }
}
