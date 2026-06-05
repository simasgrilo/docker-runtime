"""Module to execute the command that will create a new namespace and assign
   the containers to be run on them.
"""

import subprocess
from typing import List, Optional, IO
from enum import Enum
from .output_handler import OutputHandler

class ProgramType(Enum):
   syscall = 0
   ccrun = 1

class Executor:
   """ Class to execute a command as passed by the Interpreter machine"""
   #stopped at: define the command executor will exec based on the type:
   # whether it's run or it's ccrun -> use an enum for this
   def __init__(self, command: List[str], 
                type: ProgramType, 
                args: Optional[List[str]],
                output_handler: Optional[OutputHandler]):
      self.command = command
      self.type = type
      self.args = args
      self.output_handler = output_handler
\
   def exec(self):
      #TODO some exception handling?
      #print("le", self.command, self.args)
      if self.type == ProgramType.syscall:
         subprocess.run(args=self.command + self.args)
      if self.type == ProgramType.ccrun:
         params = self.command + self.args if self.args else self.command
         if not self.output_handler:
            subprocess.run(params)
         else:
            self.output_handler.open_fp()
            subprocess.run(params,stdout=subprocess.STDOUT)
            self.output_handler.close_fp()
      
