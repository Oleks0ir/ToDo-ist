const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const { spawnSync } = require('node:child_process');

const repoRoot = path.resolve(__dirname, '..');
const binary = path.resolve(process.argv[2] || path.join(repoRoot, 'build-fix', 'todoist.exe'));
const workDir = fs.mkdtempSync(path.join(repoRoot, '.issue1-test-'));

function run(args, input = '') {
    const result = spawnSync(binary, args, {
        cwd: workDir,
        input,
        encoding: 'utf8',
    });
    if (result.error) throw result.error;
    return {
        status: result.status,
        output: `${result.stdout || ''}${result.stderr || ''}`,
    };
}

function ok(args, input = '') {
    const result = run(args, input);
    assert.equal(result.status, 0, `${args.join(' ')} failed:\n${result.output}`);
    return result;
}

function readJson(relativePath) {
    return JSON.parse(fs.readFileSync(path.join(workDir, relativePath), 'utf8'));
}

function readJob() {
    return readJson('.todoist/jobs/default.json');
}

function readConfig() {
    return readJson('.todoist/config.json');
}

try {
    fs.mkdirSync(path.join(workDir, '.todoist', 'jobs'), { recursive: true });
    fs.copyFileSync(
        path.join(repoRoot, 'installer', 'data', 'config.json'),
        path.join(workDir, '.todoist', 'config.json'),
    );
    fs.copyFileSync(
        path.join(repoRoot, 'installer', 'data', 'jobs', 'default.json'),
        path.join(workDir, '.todoist', 'jobs', 'default.json'),
    );

    // Exact reproduction from issue #1: linking must not corrupt counters/state.
    ok(['-n', 'api']);
    ok(['-n', 'a']);
    ok(['-n', 'b']);
    ok(['-c', 'b']);
    ok(['-l', 'a', 'b', 'api']);

    let job = readJob();
    assert.equal(job.api.state, 'p');
    assert.equal(job.api.number_of_children, 2);
    assert.equal(job.api.successful_children, 1);
    assert.equal(job.root.state, 'p');
    assert.equal(job.root.number_of_children, 3);
    assert.equal(job.root.successful_children, 1);
    assert.match(ok(['-r', 'api']).output, /Status: p \[1\/2\]/);

    // Duplicate creation must not claim that a task was created or succeeded.
    const beforeDuplicate = readJob();
    const duplicate = ok(['-n', 'api']);
    assert.doesNotMatch(duplicate.output, /Success/);
    assert.doesNotMatch(duplicate.output, /New Task created/);
    assert.deepEqual(readJob(), beforeDuplicate);

    // Deleting the last created task must leave -p on an existing task.
    ok(['-n', 'temporary']);
    ok(['-d', 'temporary']);
    job = readJob();
    let config = readConfig();
    assert.equal(job.temporary, undefined);
    assert.ok(job[config.currentPos.lastTaskCreated]);
    const previous = config.currentPos.lastTaskCreated;
    assert.match(ok(['-r', '-p']).output, new RegExp(`Task Name: ${previous} `));

    // Reparenting during deletion with R must rebuild all affected counters.
    ok(['-n', 'parent']);
    ok(['-n', 'child', 'parent']);
    ok(['-d', 'parent'], 'R\n');
    job = readJob();
    assert.equal(job.parent, undefined);
    assert.equal(job.child.parent, 'root');
    assert.equal(job.root.number_of_children, 4);
    assert.equal(job.root.successful_children, 1);
    assert.equal(job.api.number_of_children, 2);
    assert.equal(job.api.successful_children, 1);

    // Ordinary completion still propagates up the tree.
    ok(['-n', 'done-parent']);
    ok(['-n', 'done-child', 'done-parent']);
    ok(['-c', 'done-child']);
    job = readJob();
    assert.equal(job['done-parent'].state, 'c');
    assert.equal(job['done-parent'].number_of_children, 1);
    assert.equal(job['done-parent'].successful_children, 1);

    // Purging a subtree also repairs -p and persists valid JSON.
    ok(['-n', 'purge']);
    ok(['-n', 'purge-child', 'purge']);
    ok(['-n', 'purge-grand', 'purge-child']);
    ok(['-d', 'purge'], 'Y\n');
    job = readJob();
    config = readConfig();
    assert.equal(job.purge, undefined);
    assert.equal(job['purge-child'], undefined);
    assert.equal(job['purge-grand'], undefined);
    assert.ok(job[config.currentPos.lastTaskCreated]);
    assert.doesNotThrow(() => readJob());

    // Preserve the existing explicit forced-completion confirmation flow.
    ok(['-n', 'forced-parent']);
    ok(['-n', 'forced-child', 'forced-parent']);
    ok(['-c', 'forced-parent'], 'Y\n');
    assert.equal(readJob()['forced-parent'].state, 'c');

    console.log('issue #1 correctness regressions passed');
} finally {
    fs.rmSync(workDir, { recursive: true, force: true });
}
