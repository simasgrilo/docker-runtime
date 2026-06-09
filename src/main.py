
import sys
from src.processor.interpreter import Interpreter

def main():
    exec = Interpreter(None)
    exec.run(sys.argv)

if __name__ == '__main__':
    main()