import java.io.*;
import java.net.*;

public class HttpDemoServer {

    public static void main(String[] args) throws Exception {
        ServerSocket server = new ServerSocket(8080);
        System.out.println("Server running on http://localhost:8080");
        while (true) {
            Socket s = server.accept();
            new Thread(() -> handle(s)).start();
        }
    }

    static void handle(Socket s) {
        try {
            s.setSoTimeout(5000);
            BufferedReader in = new BufferedReader(new InputStreamReader(s.getInputStream()));
            OutputStream out = s.getOutputStream();

            while (true) {
                String line = in.readLine();
                if (line == null || line.isEmpty()) break;
                System.out.println("REQUEST: " + line);
                String[] p = line.split(" ");
                if (p.length != 3) {
                    send(out, "HTTP/1.1", 400, "Bad Request", "Bad request line", "", false);
                    break;
                }
                String method = p[0], path = p[1], version = p[2];

                boolean hasHost = false;
                String connection = "";
                int length = 0;
                String h;
                while ((h = in.readLine()) != null && !h.isEmpty()) {
                    String low = h.toLowerCase();
                    if (low.startsWith("host:")) hasHost = true;
                    if (low.startsWith("connection:")) connection = low.substring(11).trim();
                    if (low.startsWith("content-length:")) length = Integer.parseInt(low.substring(15).trim());
                }

                String body = "";
                if (length > 0) {
                    char[] buf = new char[length];
                    in.read(buf, 0, length);
                    body = new String(buf);
                }

                if (version.equals("HTTP/2.0")) {
                    send(out, "HTTP/1.1", 200, "OK",
                         "HTTP/2.0 detected (simulated). Real HTTP/2 has binary frames, "
                       + "multiplexing, header compression and server push.", "", false);
                    break;
                }
                if (!version.startsWith("HTTP/1.")) {
                    send(out, "HTTP/1.1", 505, "HTTP Version Not Supported",
                         "Version " + version + " not supported", "", false);
                    break;
                }
                String v = version;
                if (!version.equals("HTTP/1.0") && !version.equals("HTTP/1.1")) {
                    v = "HTTP/1.1";
                }

                boolean keepAlive;
                if (v.equals("HTTP/1.1")) keepAlive = !connection.equals("close");
                else keepAlive = connection.equals("keep-alive");

                if (v.equals("HTTP/1.1") && !hasHost) {
                    send(out, v, 400, "Bad Request", "Host header is required in HTTP/1.1", "", false);
                    break;
                }

                int code = 200;
                String reason = "OK";
                String text = "";
                String extra = "";

                if (method.equals("PUT") || method.equals("DELETE")) {
                    code = 405; reason = "Method Not Allowed"; text = "Use GET or POST";
                    extra = "Allow: GET, POST\r\n";
                } else if (!method.equals("GET") && !method.equals("POST")) {
                    code = 501; reason = "Not Implemented"; text = "Method " + method + " not implemented";
                } else if (path.equals("/")) {
                    text = "<h2>HTTP Demo</h2><ul>"
                         + "<li><a href='/hello'>/hello - 200 OK</a></li>"
                         + "<li><a href='/nocontent'>/nocontent - 204 No Content</a></li>"
                         + "<li><a href='/old'>/old - 301 Moved Permanently</a></li>"
                         + "<li><a href='/temp'>/temp - 302 Found</a></li>"
                         + "<li><a href='/cached'>/cached - 304 Not Modified</a></li>"
                         + "<li><a href='/bad'>/bad - 400 Bad Request</a></li>"
                         + "<li><a href='/secret'>/secret - 401 Unauthorized</a></li>"
                         + "<li><a href='/forbidden'>/forbidden - 403 Forbidden</a></li>"
                         + "<li><a href='/abc'>/abc - 404 Not Found</a></li>"
                         + "<li><a href='/error'>/error - 500 Internal Server Error</a></li>"
                         + "<li><a href='/unavailable'>/unavailable - 503 Service Unavailable</a></li>"
                         + "</ul>"
                         + "<form method='POST' action='/hello'>"
                         + "<input name='name' placeholder='your name'>"
                         + "<button>Send POST (201 Created)</button></form>";
                } else if (path.equals("/hello")) {
                    if (method.equals("POST")) {
                        code = 201; reason = "Created"; text = "Created. Data received: " + body;
                    } else {
                        text = "Hello from the Java HTTP server!";
                    }
                } else if (path.equals("/nocontent")) {
                    code = 204; reason = "No Content";
                } else if (path.equals("/old")) {
                    code = 301; reason = "Moved Permanently"; text = "Moved to /hello";
                    extra = "Location: /hello\r\n";
                } else if (path.equals("/temp")) {
                    code = 302; reason = "Found"; text = "Temporarily at /hello";
                    extra = "Location: /hello\r\n";
                } else if (path.equals("/cached")) {
                    code = 304; reason = "Not Modified";
                } else if (path.equals("/bad")) {
                    code = 400; reason = "Bad Request"; text = "Your request was bad";
                } else if (path.equals("/secret")) {
                    code = 401; reason = "Unauthorized"; text = "Login required";
                    extra = "WWW-Authenticate: Basic realm=\"demo\"\r\n";
                } else if (path.equals("/forbidden")) {
                    code = 403; reason = "Forbidden"; text = "You cannot access this";
                } else if (path.equals("/error")) {
                    code = 500; reason = "Internal Server Error"; text = "Something broke on the server";
                } else if (path.equals("/unavailable")) {
                    code = 503; reason = "Service Unavailable"; text = "Try again later";
                    extra = "Retry-After: 30\r\n";
                } else {
                    code = 404; reason = "Not Found"; text = "Page " + path + " not found";
                }

                send(out, v, code, reason, text, extra, keepAlive);
                if (!keepAlive) break;
            }
            s.close();
        } catch (Exception e) {
            try { s.close(); } catch (IOException ignored) {}
        }
    }

    static void send(OutputStream out, String version, int code, String reason,
                     String body, String extra, boolean keepAlive) throws IOException {
        if (code == 204 || code == 304) body = "";
        byte[] data = body.getBytes();
        String head = version + " " + code + " " + reason + "\r\n"
                + "Server: JavaDemoServer\r\n"
                + "Content-Type: text/html\r\n"
                + "Content-Length: " + data.length + "\r\n"
                + "Connection: " + (keepAlive ? "keep-alive" : "close") + "\r\n"
                + extra
                + "\r\n";
        out.write(head.getBytes());
        out.write(data);
        out.flush();
        System.out.println("RESPONSE: " + version + " " + code + " " + reason);
    }
}
