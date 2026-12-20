const assert = require('node:assert/strict');
const { spawnSync } = require('node:child_process');
const fs = require('node:fs');
const { tmpdir } = require('node:os');
const path = require('node:path');
const { test } = require('node:test');
const { main } = require('./run.cjs');
const { select } = require('./plan.cjs');
const { suites } = require('./suites.cjs');

function cli(args, env = {}) {
    return spawnSync(process.execPath, [path.join(__dirname, 'run.cjs'), ...args], {
        encoding: 'utf8',
        windowsHide: true,
        env: { ...process.env, ...env },
    });
}

test('인수가 없으면 로컬 녹화와 수치표가 필요 없는 검사만 선택한다', () => {
    // given
    const required = ['runner', 'unit', 'combat', 'ark'];

    // when
    const result = select([], suites);

    // then
    assert.deepEqual(result, required);
});

test('full은 동작과 촬영 및 스킬 데이터 검사를 포함한다', () => {
    // given
    const args = ['full'];

    // when
    const result = select(args, suites);

    // then
    assert.deepEqual(result, ['runner', 'unit', 'combat', 'ark', 'motion', 'capture', 'data']);
});

test('상속된 속성은 검사 이름으로 허용하지 않는다', () => {
    // given
    const invalid = ['constructor'];

    // when
    const result = cli(invalid);

    // then
    assert.equal(result.status, 2);
});

test('검사 이름을 두 개 보내면 사용법 오류로 종료한다', () => {
    // given
    const extra = ['combat', 'ark'];

    // when
    const result = cli(extra);

    // then
    assert.equal(result.status, 2);
});

test('앞 검사가 실패해도 뒤 검사를 실행하고 전체 실패를 알린다', () => {
    // given
    const completed = [];
    const catalog = {
        first: {
            run() {
                throw new Error('expected failure');
            },
        },
        last: {
            run() {
                completed.push('last');
            },
        },
    };
    const silent = { log() {}, error() {} };

    // when
    const status = main(['all'], catalog, silent);

    // then
    assert.deepEqual({ status, completed }, { status: 1, completed: ['last'] });
});

test('선택한 검사가 성공하면 종료 코드가 0이다', () => {
    // given
    const requested = { quick: { run() {} } };
    const silent = { log() {}, error() {} };

    // when
    const status = main(['quick'], requested, silent);

    // then
    assert.equal(status, 0);
});

test('컴파일러 실행 실패 시 종료 코드 1을 반환하고 생성한 임시 폴더만 제거한다', (t) => {
    // given
    const dir = fs.mkdtempSync(path.join(tmpdir(), 'baltan-runner-'));
    t.after(() => fs.rmdirSync(dir));
    const env = { TMP: dir, TEMP: dir, TMPDIR: dir, CXX: path.join(dir, 'missing-compiler') };

    // when
    const result = cli(['combat'], env);

    // then
    assert.equal(result.status, 1);
    assert.match(result.stderr, /missing-compiler/);
    assert.deepEqual(fs.readdirSync(dir), []);
});
