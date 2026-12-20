const { run, requireFile } = require('./process.cjs');
const { runCpp, combatSummary } = require('./cpp.cjs');

const python = process.env.PYTHON || (process.platform === 'win32' ? 'python' : 'python3');

function checkMotion() {
    const hint = 'UE에서 -ValtanStudy로 전투 동작을 기록하세요.';
    requireFile('Saved/Valtan/poses.csv', hint);
    requireFile('Saved/Valtan/contact.csv', hint);
    run(process.execPath, ['Tests/valtan.cjs']);
}

function checkCapture() {
    requireFile('Saved/Valtan/poses.csv', 'UE에서 -ValtanStudy로 전투 화면을 기록하세요.');
    run(process.execPath, ['--test', 'Tests/runner/capture.cjs']);
}

function checkData() {
    requireFile('Reference/Coordination/Data/Skills.csv', '별도 스킬 CSV 자료가 필요합니다.');
    run(python, ['-B', 'Tests/check_skill_data.py']);
}

const suites = {
    runner: { run: () => run(process.execPath, ['--test', 'Tests/runner/runner.test.cjs']) },
    unit: {
        run: () =>
            run(python, [
                '-B',
                '-m',
                'unittest',
                'discover',
                '-s',
                'Tests',
                '-p',
                'test_*.py',
                '-v',
            ]),
    },
    combat: { run: () => runCpp('Tests/sim.cpp', combatSummary) },
    ark: { run: () => runCpp('Tests/ark.cpp') },
    motion: { run: checkMotion, localOnly: true },
    capture: { run: checkCapture, localOnly: true },
    data: { run: checkData, localOnly: true },
};

module.exports = { suites };
