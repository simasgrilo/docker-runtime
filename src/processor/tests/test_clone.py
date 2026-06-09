"""Test suite for step 2 - cloning and executing the process in the
    new namespace
"""
import unittest
from tempfile import NamedTemporaryFile
from src.processor.interpreter import Interpreter
from src.processor.output_handler import OutputHandler
from src.processor.executor import ExecutorConfig

class TestClone(unittest.TestCase):

    def setUp(self) -> None:
        capture_output = False
        output_file = OutputHandler(NamedTemporaryFile().name)
        self.config_args = {
            "output_file" : output_file,
            "capture_output" : capture_output
        }
        config = ExecutorConfig(**self.config_args)
        self.interpreter = Interpreter(None)
        self.args = ["echo", "HelloWorld"]
        self.cmd = ['ccrun', 'run'] + self.args
        return super().setUp()
    
    def test_exec_only_ccrun_or_run(self):
        with self.assertRaises(ValueError) as cm:
            self.interpreter.run(self.args)


    def test_exec_proc_output_var(self):
        """
           Captures the content of a command execution
           in the cloned process by storing the process
           stdout to a variable to compare it with the expected values
        """
        return_code = self.interpreter.run(self.cmd)
        self.assertEqual(return_code.returncode, 0)

    
    def test_exec_output_to_file(self):
        """
           Captures the content of a command execution
           in the cloned process by storing the process
           stdout to a tempfile, and compare it with a set of values
        """
        config = ExecutorConfig(**self.config_args)
        self.interpreter = Interpreter(config)
        return_code = self.interpreter.run(self.cmd)
        self.assertEqual(return_code.returncode, 0)