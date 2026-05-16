
import sys
from src.processor.interpreter import Interpreter

def main():
    exec = Interpreter()
    args = sys.argv[1::]
    exec.run(args)

if __name__ == '__main__':
    main()