"""Module to handle outputs for processes generated"""


class OutputHandler:
    """Class that contains the output logic for processes cloned in the interpreter
       if required
    """
    def __init__(self, path: str):
        self.fp_path = path
        self.fp = None
    
    def open_fp(self):
        if self.fp:
            return
        self.fp = open(self.fp_path, 'wt')

    def get_fp(self):
        return self.fp

    def close(self):
        if not self.fp:
            return
        self.fp.close()