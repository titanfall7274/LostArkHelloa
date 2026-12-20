const { spawnSync } = require('node:child_process');
const { statSync } = require('node:fs');
const path = require('node:path');

const root = path.resolve(__dirname, '../..');

function requireFile(file, hint) {
    if (!statSync(path.join(root, file), { throwIfNoEntry: false })?.isFile()) {
        throw new Error(`${file} 없음. ${hint}`);
    }
}

function run(command, args, summary) {
    const result = spawnSync(command, args, {
        cwd: root,
        windowsHide: true,
        encoding: 'utf8',
        stdio: ['ignore', summary ? 'pipe' : 'inherit', 'inherit'],
    });
    if (result.error) throw result.error;
    if (result.status !== 0) {
        if (result.stdout) process.stderr.write(result.stdout);
        throw new Error(`${command} 종료 코드 ${result.signal ?? result.status}`);
    }
    if (summary) console.log(summary(result.stdout));
}

module.exports = { requireFile, run };
