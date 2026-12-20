const { suites } = require('./suites.cjs');
const { select, executePlan } = require('./plan.cjs');

function main(args, catalog = suites, output = console) {
    const selection = select(args, catalog);
    if (!selection) {
        const choices = ['all', 'full', ...Object.keys(catalog)].join('|');
        output.error(`사용법   node Tests/runner/run.cjs [${choices}]`);
        return 2;
    }

    return executePlan(selection, catalog, output);
}

if (require.main === module) process.exitCode = main(process.argv.slice(2));

module.exports = { main };
