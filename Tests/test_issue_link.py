"""Run the issue gate embedded in the workflow with offline GitHub responses."""

import json
import tempfile
import textwrap
import unittest
from pathlib import Path
from unittest.mock import patch


def issue_check():
    workflow = Path(".github/workflows/ci.yml").read_text(encoding="utf8")
    snippet = workflow.split("python3 - <<'PY'\n", 1)[1].split("\n          PY", 1)[0]
    return compile(textwrap.dedent(snippet), "issue-gate", "exec")


def validate(body, **target):
    with tempfile.TemporaryDirectory() as folder:
        event = Path(folder) / "pull.json"
        event.write_text(json.dumps({"pull_request": {"body": body}}), encoding="utf8")
        env = {"GITHUB_EVENT_PATH": str(event), "GITHUB_REPOSITORY": "sample/baltan"}
        response = json.dumps({"state": "open", **target})
        with (
            patch.dict("os.environ", env),
            patch("subprocess.check_output", return_value=response) as api,
        ):
            exec(issue_check(), {})
            return sorted(call.args[0][-1] for call in api.call_args_list)


class IssueLinks(unittest.TestCase):
    def test_split_requires_remaining_work(self):
        # given
        split = "Part of #5"

        # when
        targets = validate(split + "\n남은 작업 모델과 게임 연결")
        with self.assertRaises(SystemExit) as missing:
            validate(split)

        # then
        self.assertEqual(targets, ["repos/sample/baltan/issues/5"])
        self.assertIn("Closes", str(missing.exception))

    def test_closes_each_issue_once(self):
        # given
        body = "## 관련 이슈\r\nCloses #17\r\nCloses #19\r\nCloses #17"

        # when
        targets = validate(body)

        # then
        self.assertEqual(
            targets, ["repos/sample/baltan/issues/17", "repos/sample/baltan/issues/19"]
        )

    def test_rejects_placeholders_examples_and_references(self):
        # given
        examples = (
            None,
            "Closes #",
            "<!-- Closes #5 -->",
            "```md\nCloses #3\n```",
            "Refs #2",
            "Closes #2\nRefs #4",
            "Closes #0",
        )
        for sample in examples:
            with self.subTest(sample=sample):
                # when
                failure = self.assertRaises(SystemExit)
                with failure:
                    validate(sample)

                # then
                self.assertIn("Closes #번호", str(failure.exception))

    def test_requires_live_issue(self):
        # given
        for item in ({"state": "closed"}, {"pull_request": {}}):
            with self.subTest(item=item):
                # when
                with self.assertRaises(SystemExit) as failure:
                    validate("Closes #8", **item)

                # then
                self.assertIn("#8번", str(failure.exception))
