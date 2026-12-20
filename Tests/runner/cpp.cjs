const fs = require('node:fs');
const { tmpdir } = require('node:os');
const path = require('node:path');
const { run } = require('./process.cjs');

const compiler = process.env.CXX || 'g++';

function compile(source, binary) {
    run(compiler, ['--version'], (text) => text.split('\n')[0].trim());
    const diagnostics = ['-Wall', '-Wextra', '-Werror'];
    run(compiler, ['-std=c++20', '-O2', '-UNDEBUG', ...diagnostics, source, '-o', binary]);
}

function runCpp(source, summary) {
    const dir = fs.mkdtempSync(path.join(tmpdir(), 'baltan-'));
    const binary = path.join(dir, process.platform === 'win32' ? 'check.exe' : 'check');
    try {
        compile(source, binary);
        run(binary, [], summary);
    } finally {
        fs.rmSync(binary, { force: true });
        fs.rmdirSync(dir);
    }
}

function combatSummary(text) {
    const builds = ['고독한 기사', '전투 태세', '헬탄 2관'];
    const results = [...text.matchAll(/^result .*?hp (\d+) boss 0 counters (\d+) time ([\d.]+)/gm)];
    if (results.length !== builds.length) return text;
    return results
        .map(
            ([, hp, counters, seconds], index) =>
                `${builds[index]} 승리 · ${seconds}초 · 남은 체력 ${hp} · 카운터 ${counters}회`,
        )
        .join('\n');
}

module.exports = { runCpp, combatSummary };
