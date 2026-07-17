"""Base class for main program command interpreter"""

import subprocess
import os
from typing import List, Optional
from .executor import Executor, ProgramType, ExecutorConfig

class Interpreter:
    """class to interpret the command to be run"""
    def __init__(self, config_args: ExecutorConfig | None):
        self.command = None
        self.args = []
        self.config_args = config_args
        #TODO: arrumar de self.config o diretório onde o arquivo será salvo.

    def parse(self, args: List[str]):
        """Arguments parsing - this might be handed to a marshaller later
           TODO: check for any security issues that this can represent - I
           want to run only 'run' command, and no arbitraty calls (e.g., get rid
           of chmod or sudo calls in here)
        """
        self.command = self.determine_command(args[1], args[2::])

    def determine_command(self, command: str, args) -> Optional[Executor]:
        """
        Method to determine whether this is to spawn the namespace or the execution
        of ccrun within the new namespace.
        the idea is to know when to spawn the process (e.g., if the full command
        is passed - "ccrun run <command> <args>", ccrun will spawn a new process passing
        as arguments only "run <command> <args>". The spanwed process will
        then run the command interpreter "recursively" and execute it in the namespace 
        """
        if command.lower() != 'run' and command.lower() != 'ccrun':
           raise ValueError("Command not recognized")
        # TODO move the reference to .venv to the standard
        # Python implementation, or get a .env file or some sort
        # of variable to point to the Python installation to be used 
        # TODO namespace should be parametrized?
        # note: this assumes that the libc call made in the C program is compiled.
        # a makefile will be required later on.
        # note: having the python main program triggered from execv requires privileged access
        command_strategy = {
            'ccrun': Executor(['./src/processor/libc/namespace', 'container'], 
                              ProgramType.syscall, ['/home/erick/Documents/projects/docker-runtime/.venv/bin/python3', 
                                                    '/home/erick/Documents/projects/docker-runtime/src/main.py'] + args
                                                    , self.config_args),
            'run': Executor(['./src/processor/libc/container'], ProgramType.ccrun, args, self.config_args)
        }
        try:
            exec_cmd = command_strategy[command]
        except KeyError as exc:
            raise ValueError(f'Command {command} not recognized') from exc
        return exec_cmd
    
    def run(self, args: List[str]):
        self.parse(args)
        if not self.command:
            raise ValueError("Command not recognized")
        return_code = -1
        try:
            return_code = self.command.exec() # type: ignore
        except Exception as e:
            print(e)
        return return_code