import os
import subprocess
import json
from http.server import HTTPServer, SimpleHTTPRequestHandler

class GUIHandler(SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory="gui", **kwargs)

    def do_POST(self):
        if self.path == '/compile':
            content_length = int(self.headers['Content-Length'])
            post_data = self.rfile.read(content_length)
            req = json.loads(post_data.decode('utf-8'))
            code = req.get('code', '')

            with open('temp_gui.luau', 'w') as f:
                f.write(code)

            try:
                # Run the actual compiler
                result = subprocess.run(
                    ['.\\luauc.exe', 'temp_gui.luau'], 
                    capture_output=True, 
                    text=True,
                    encoding='utf-8',
                    errors='replace'
                )
                output = (result.stdout if result.stdout else "") + (result.stderr if result.stderr else "")
            except Exception as e:
                output = str(e)

            self.send_response(200)
            self.send_header('Content-type', 'application/json')
            self.end_headers()
            self.wfile.write(json.dumps({'output': output}).encode('utf-8'))
            return
        
        super().do_POST()

if __name__ == '__main__':
    server_address = ('', 8080)
    httpd = HTTPServer(server_address, GUIHandler)
    print("Welcome to Luau Web Server!")
    print("Serving GUI at: http://localhost:8080")
    print("Press Ctrl+C to stop.")
    try:
        httpd.serve_forever()
    except KeyboardInterrupt:
        pass
    
    import sys
    print(sys.modules.keys())

    print("Server stopped.")

