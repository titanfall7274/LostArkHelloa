const assert = require('node:assert/strict');
const { test } = require('node:test');
const fs = require('node:fs');
const path = require('node:path');

const recording = path.resolve(__dirname, '../../Saved/Valtan');
const frameCount = 490;

test('촬영 이미지가 f0000부터 f0489까지 빠짐없이 이어진다', () => {
    // given
    const expected = Array.from(
        { length: frameCount },
        (_, index) => 'f' + String(index).padStart(4, '0') + '.png',
    );

    // when
    const frames = fs
        .readdirSync(recording, { withFileTypes: true })
        .filter((entry) => entry.isFile() && /^f\d+\.png$/i.test(entry.name))
        .map((entry) => entry.name)
        .sort();

    // then
    assert.deepEqual(frames, expected);
});

test('모노 PCM 오디오 길이가 30fps 촬영 시간과 일치한다', () => {
    // given
    const sampleRate = 24000;
    const bytesPerSample = 2;
    const framesPerSecond = 30;

    // when
    const audioBytes = fs.statSync(path.join(recording, 'audio.pcm')).size;

    // then
    assert.equal(audioBytes, (frameCount * sampleRate * bytesPerSample) / framesPerSecond);
});

test('발탄이 65번 프레임부터 중갑을 벗은 상태로 기록된다', () => {
    // given
    const poses = fs.readFileSync(path.join(recording, 'poses.csv'), 'utf8');
    const expected = Array.from({ length: frameCount }, (_, index) => (index < 65 ? '1' : '0'));

    // when
    const armor = poses
        .trimEnd()
        .split(/\r?\n/)
        .map((row) => row.split(',').at(-1));

    // then
    assert.deepEqual(armor, expected);
});
