import unittest

from Tools.ci.review import check_size, count_changed_lines


class ReviewTest(unittest.TestCase):
    def test_counts_removals_and_test_changes(self):
        # given
        stats = "\0".join(["200\t3\tsrc.cpp", "-\t-\tmodel.blend", "200\t97\tTests/test input.py"])

        # when
        lines = count_changed_lines(stats)

        # then
        self.assertEqual(lines, 500)

    def test_accepts_exact_limit(self):
        # given
        lines = 500

        # when
        result = check_size(lines)

        # then
        self.assertIsNone(result)

    def test_rejects_one_line_over_limit(self):
        # given
        lines = 501

        # when
        def submit():
            check_size(lines)

        # then
        self.assertRaisesRegex(ValueError, "501", submit)
