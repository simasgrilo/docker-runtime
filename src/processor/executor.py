"""Module to execute the command that will create a new namespace and assign
   the containers to be run on them.
"""

import subprocess
from typing import List, Optional
from enum import Enum
from .output_handler import OutputHandler

class ProgramType(Enum):
   syscall = 0
   ccrun = 1

class ExecutorConfig:
    """
       Dataclass to state the config parameters the Interpreter needs to have
    """

    def __init__(self, **kwargs):
        self.output_file = kwargs.get('output_file')
        self.capture_output = kwargs.get('capture_output')


class Executor:
   """ Class to execute a command as passed by the Interpreter machine"""
   #stopped at: define the command executor will exec based on the type:
   # whether it's run or it's ccrun -> use an enum for this
   def __init__(self, command: List[str], 
                type: ProgramType, 
                args: Optional[List[str]],
                config: Optional[ExecutorConfig]):
      self.command = command
      self.type = type
      self.args = args
      self.output_handler = config.output_file if config else None
      self.capture_output = config.capture_output if config else False
\
   def exec(self):
      #TODO some exception handling?
      ret_code = None
      if self.type == ProgramType.syscall:
         ret_code = subprocess.run(args=self.command + self.args)
      if self.type == ProgramType.ccrun:
         params = self.command + self.args if self.args else self.command
         if not self.output_handler:
            ret_code = subprocess.run(params, capture_output=self.capture_output)
         else:
            self.output_handler.open_fp()
            ret_code = subprocess.run(params,stdout=self.output_handler.get_fp())
            self.output_handler.close()
      return ret_code
