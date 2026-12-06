// Doom in the browser (Woof!, the Chosen web launcher)
var DOOM_IWADS = ['doom2.wad', 'plutonia.wad', 'tnt.wad', 'doom.wad', 'doom1.wad', 'freedoom2.wad', 'freedoom1.wad',
                  'chex.wad', 'hacx.wad', 'rekkr.wad'];
window.CHOSEN_GAME = {
    id: 'doom',
    title: 'Doom',
    module: './woof.js',
    root: '/doom',
    saves: '/libsdl',
    joinArgs: function (name) { return ['-online_join', name]; },
    keyArgs: function (key) { return ['-online_key', key]; },
    // Woof!'s own resources (woof.pk3), next to the program
    extra: [{ url: 'woof.pk3', path: '/woof.pk3' }],
    needed: [{ test: new RegExp('^(' + DOOM_IWADS.join('|').replace(/\./g, '\.') + ')$', 'i') }],
    // the first IWAD there is the game; other .wad files are loaded as PWADs
    argsFor: function (files) {
        var lower = files.map(function (f) { return f.toLowerCase(); });
        var iwad = DOOM_IWADS.filter(function (w) { return lower.indexOf(w) >= 0; })[0];
        var args = ['-iwad', '/doom/' + files[lower.indexOf(iwad)]];
        var pwads = files.filter(function (f) { return /\.(wad|deh|bex|zip|pk3)$/i.test(f) && DOOM_IWADS.indexOf(f.toLowerCase()) < 0; });
        if (pwads.length) args = args.concat(['-file'], pwads.map(function (f) { return '/doom/' + f; }));
        return args;
    },
    help: 'Needed: an IWAD - <code>DOOM.WAD</code>, <code>DOOM2.WAD</code>, <code>TNT.WAD</code>, <code>PLUTONIA.WAD</code> ' +
          '(Steam, GOG) or the free <code>freedoom1.wad</code> / <code>freedoom2.wad</code>. Other <code>.wad</code> files ' +
          'you pick are loaded as mods.'
};
