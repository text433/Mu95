#!/usr/bin/env python3
"""Mu-Linux web client page: Spanish -> English.

From English the page itself goes to Latvian or Russian (lang.patch, lang/page.txt).

Usage: translate.py <shell.html>   (edits the file in place)
Every text must be found; a new Mu-Linux version that rewords one stops the build.
"""
import sys

TEXTS = [
    ('<html lang="es">', '<html lang="en">'),
    # "Add to Home screen" makes an icon that opens the game full screen.
    ('<title>Mu Online</title>', '<title>MU Online</title>\n'
     '<link rel="manifest" href="app/app.webmanifest">\n<link rel="icon" href="app/icon-192.png">'),
    ('title="Pantalla completa: el juego recibe todas las teclas (Ctrl+número, Ctrl+W...)">Pantalla completa<', 'title="Full screen">Full screen<'),
    ('Elegí las opciones mientras se prepara el juego', 'Choose your options while the game loads'),
    ('id="note">Cargando…<', 'id="note">Loading…<'),
    ('disabled>Jugar<', 'disabled>Play<'),
    ('Lanzar el skill elegido al monstruo más cercano', 'Use the chosen skill on the nearest monster'),
    ('title="Golpe básico"', 'title="Basic attack"'),
    ('title="Inventario">Bolso<', 'title="Inventory">Bag<'),
    ('title="Personaje">Pj<', 'title="Character">Char<'),
    ('title="Elegir skill"', 'title="Choose a skill"'),
    ('title="Party, guild y trade"', 'title="Party, guild and trade"'),
    ('title="Menú de mapas">Mapas<', 'title="Maps">Maps<'),
    ('title="Horarios de eventos">Eventos<', 'title="Event times">Events<'),
    ('title="Abre el teclado del celular"', 'title="Open the keyboard"'),
    ('title="Menú del juego">Menú<', 'title="Game menu">Menu<'),
    ('Mostrar u ocultar los botones', 'Show or hide the buttons'),
    ('>Invitar a party<', '>Invite to party<'),
    ('>Tradear<', '>Trade<'),
    ('>Invitar a guild<', '>Invite to guild<'),
    ('>Ver party<', '>Show party<'),
    ('>Ver guild<', '>Show guild<'),
    ('Ocultar lo que se escribe (contraseñas)', 'Hide what you type (passwords)'),
    ('Pasar al campo siguiente', 'Next field'),
    ('title="Cerrar el teclado"', 'title="Close the keyboard"'),
    ('Girá el celular: el juego se ve acostado.', 'Turn your phone sideways to play.'),
    ("title: 'Pantalla'", "title: 'Screen'"),
    ("label: 'Resolución'", "label: 'Resolution'"),
    ('Automática (la de la página)', 'Automatic (page size)'),
    ("'480 de alto'", "'480 lines'"), ("'600 de alto'", "'600 lines'"), ("'720 de alto'", "'720 lines'"),
    ("'768 de alto'", "'768 lines'"), ("'900 de alto'", "'900 lines'"), ("'1080 de alto'", "'1080 lines'"),
    ("'Pantalla completa al entrar'", "'Start in full screen'"),
    ("'Límite de FPS'", "'FPS limit'"),
    ("'Sin límite'", "'No limit'"),
    ("title: 'Gráficos'", "title: 'Graphics'"),
    ("'Calidad de texturas'", "'Texture quality'"),
    ("'Mipmaps + bicúbico'", "'Mipmaps + bicubic'"),
    ("'Texturas HD'", "'HD textures'"),
    ("label: 'Sombras'", "label: 'Shadows'"),
    ("'Luces dinámicas'", "'Dynamic lights'"),
    ("[1, 'Normales'], [2, 'Altas']", "[1, 'Normal'], [2, 'High']"),
    ("'Brillo (bloom)'", "'Bloom'"),
    ("[2, 'Alto']", "[2, 'High']"),
    ("'Distancia de dibujado'", "'Draw distance'"),
    ("'Agua mejorada'", "'Better water'"),
    ("'Efecto bajo el agua (Atlans)'", "'Underwater effect (Atlans)'"),
    ("[1, 'Sin ondulación'], [2, 'Completo']", "[1, 'Without waves'], [2, 'Full']"),
    ("'Niebla de profundidad'", "'Depth fog'"),
    ("title: 'Controles'", "title: 'Controls'"),
    ("label: 'Controles'", "label: 'Controls'"),
    ("'Automático'", "'Automatic'"),
    ("'Clásico (mouse y teclado)'", "'Classic (mouse and keyboard)'"),
    ("'Joystick + mouse y teclado'", "'Gamepad + mouse and keyboard'"),
    ("'Táctil + joystick'", "'Touch + joystick'"),
    ("title: 'Cuenta'", "title: 'Account'"),
    ("label: 'Usuario'", "label: 'User name'"),
    ("title: 'Sonido'", "title: 'Sound'"),
    ("label: 'Sonido'", "label: 'Sound'"),
    ("label: 'Música'", "label: 'Music'"),
    ("'El juego se detuvo por un error' +", "'The game stopped because of an error' +"),
    ("'. Recargá la página para volver a entrar.'),", "'. Reload the page to play again.'),"),
    ("'Cargando datos…'", "'Loading data…'"),
    ("setNote('Listo');\n", "setNote('Ready');\n"),
    ("'No se pudo cargar la lista de archivos ('", "'Could not load the file list ('"),
    ("'). Recargá la página.'", "'). Reload the page.'"),
    ('Este navegador o dispositivo no tiene WebGPU, que el juego necesita para dibujar. ', 'This browser or device has no WebGPU, which the game needs. '),
    ('Hace falta Chrome o Edge actualizados; en celular, Android 12 o más nuevo.', 'Use an up-to-date Chrome or Edge; on a phone, Android 12 or newer.'),
    ('La página no quedó aislada (faltan cabeceras del sitio): el juego no puede arrancar.', 'The page is not isolated (site headers are missing): the game cannot start.'),
    ('Bajando datos de fondo; ya podés jugar', 'Downloading in the background; you can play now'),
    ("'Listo (gráficos al mínimo para este teléfono; se cambian arriba)' : 'Listo'", "'Ready (lowest graphics for this phone; change them above)' : 'Ready'"),
    ('Parate al lado del jugador y tocalo.', 'Stand next to the player and tap them.'),
    ('Tocá un skill para elegirlo.  Después, tocá un círculo del anillo si querés dejarlo ahí.', 'Tap a skill to choose it.  Then tap a circle on the ring to keep it there.'),
    ('Este personaje todavía no tiene skills.', 'This character has no skills yet.'),
    ("'Nv ' + state.level", "word('Lv') + ' ' + state.level"),
    ("'El juego se detuvo por un error: '", "'The game stopped because of an error: '"),
    ("+ '. Recargá la página para volver a entrar.');", "+ '. Reload the page to play again.');"),
    ('La página se abrió por HTTP y el juego necesita HTTPS: el sitio tiene que tener un certificado ', 'The page was opened over HTTP and the game needs HTTPS: the site needs a certificate '),
    ('(o abrirse desde el mismo equipo con http://localhost).', '(or open it on the same computer with http://localhost).'),
    ('La página no quedó aislada (faltan las cabeceras Cross-Origin-Opener-Policy y ', 'The page is not isolated (the headers Cross-Origin-Opener-Policy and '),
    ('Cross-Origin-Embedder-Policy del sitio): el juego no puede arrancar.', 'Cross-Origin-Embedder-Policy are missing): the game cannot start.'),
    ('No se pudo bajar el juego. Recargá la página.', 'Could not download the game. Reload the page.'),
]


def main():
    path = sys.argv[1]
    with open(path, encoding='utf-8', newline='') as f:
        page = f.read().replace('\r\n', '\n')
    missing = [old for old, _ in TEXTS if old not in page]
    if missing:
        print('Not found in the page:\n  ' + '\n  '.join(missing))
        return 1
    for old, new in TEXTS:
        page = page.replace(old, new)
    # Reuse the same artwork for the permanent shortcuts and the menu.
    from pathlib import Path
    for icon in ('inventory', 'character'):
        page = page.replace(f'touch/mu-{icon}.png', f'touch/menu-{icon}.png')
    theme = Path(__file__).with_name('touch-theme.css').read_text(encoding='utf-8')
    page = page.replace('</style>', '\n' + theme + '\n</style>', 1)
    with open(path, 'w', encoding='utf-8', newline='') as f:
        f.write(page)
    print('%d texts replaced' % len(TEXTS))
    return 0


if __name__ == '__main__':
    sys.exit(main())
