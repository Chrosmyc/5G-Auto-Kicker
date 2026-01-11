import os
from flask import Flask, render_template

app = Flask(__name__,
            template_folder=os.path.join(os.getcwd(), 'templates'),
            static_folder=os.path.join(os.getcwd(), 'static')
            )

@app.route('/')
@app.route('/index.html')
def index():
    return render_template('index.html')


def main(args=None):
    print(os.getcwd())
    app.run(debug=True)

if __name__ == '__main__':
   main()
