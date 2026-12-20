const { performance } = require('node:perf_hooks');

function select(args, catalog) {
    const [target = 'all', ...extra] = args;
    if (extra.length) return null;
    if (target === 'all') return Object.keys(catalog).filter((name) => !catalog[name].localOnly);
    if (target === 'full') return Object.keys(catalog);
    return Object.hasOwn(catalog, target) ? [target] : null;
}

function duration(start) {
    return `${((performance.now() - start) / 1000).toFixed(2)}s`;
}

function runCheck(name, check, output) {
    const start = performance.now();
    output.log(`[RUN] ${name}`);
    try {
        check.run();
        output.log(`[PASS] ${name} ${duration(start)}`);
        return true;
    } catch (error) {
        output.error(`[FAIL] ${name} ${duration(start)} — ${error.message}`);
        return false;
    }
}

function executePlan(names, catalog, output) {
    const start = performance.now();
    const failed = [];
    for (const name of names) {
        if (!runCheck(name, catalog[name], output)) failed.push(name);
    }

    output.log(`통과 ${names.length - failed.length}/${names.length} · 전체 ${duration(start)}`);
    if (failed.length) output.error(`실패   ${failed.join(', ')}`);
    return failed.length ? 1 : 0;
}

module.exports = { select, executePlan };
