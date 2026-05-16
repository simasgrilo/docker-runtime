"""Base class for main program command interpreter"""

import subprocess
from typing import List
class Interpreter:

    def __init__(self):
        self.command = None
        self.args = []

    def parse(self, args: List[str]):
        """Arguments parsing - this might be handed to a marshaller later
           TODO: check for any security issues that this can represent - I
           want to run only 'run' command, and no arbitraty calls (e.g., get rid
           of chmod or sudo calls in here)
        """
        if args[0].lower() != 'run':
           raise ValueError("Command not recognized")
        self.command = args[1]
        self.args = args[2::]
    
    def run(self, args: List[str]):
        self.parse(args)
        if not self.command:
            raise ValueError("Command not recognized")
        try:
            command = [self.command] + self.args # pyright: ignore[reportArgumentType, reportCallIssue]
            subprocess.run(command)
        except Exception as e:
            print(e)


