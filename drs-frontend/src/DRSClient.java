import java.io.*;
import java.net.Socket;
import java.util.*;

public class DRSClient {
    private static final String SERVER_HOST = "127.0.0.1";
    private static final int SERVER_PORT = 5354;
    private static final int TIMEOUT = 5000;

    public static String sendCommand(String command) throws IOException {
        Socket socket = new Socket(SERVER_HOST, SERVER_PORT);
        socket.setSoTimeout(TIMEOUT);

        PrintWriter out = new PrintWriter(new OutputStreamWriter(socket.getOutputStream()), true);
        BufferedReader in = new BufferedReader(new InputStreamReader(socket.getInputStream()));

        try {
            out.println(command);
            out.flush();

            StringBuilder response = new StringBuilder();
            String line;
            while ((line = in.readLine()) != null) {
                if (line.equals("END_RESPONSE")) {
                    break;
                }
                if (response.length() > 0) {
                    response.append("\n");
                }
                response.append(line);
            }
            return response.toString();
        } finally {
            socket.close();
        }
    }

    public static boolean createZone(String zoneName) throws IOException {
        String response = sendCommand("CREATE_ZONE:" + zoneName);
        return response.startsWith("OK");
    }

    public static boolean deleteZone(String zoneName) throws IOException {
        String response = sendCommand("DELETE_ZONE:" + zoneName);
        return response.startsWith("OK");
    }

    public static boolean addRecord(String zoneName, String name, String type, String dnsClass, int ttl, String value)
            throws IOException {
        String typeNum = getTypeNumber(type);
        String classNum = getClassNumber(dnsClass);
        String command = "ADD_RECORD:" + zoneName + ":" + name + ":" + typeNum + ":" + classNum + ":" + ttl + ":"
                + value;
        String response = sendCommand(command);
        return response.startsWith("OK");
    }

    public static boolean deleteRecord(String zoneName, String recordName) throws IOException {
        String response = sendCommand("DELETE_RECORD:" + zoneName + ":" + recordName);
        return response.startsWith("OK");
    }

    public static List<String> getZones() throws IOException {
        String response = sendCommand("GET_ZONES");
        List<String> zones = new ArrayList<>();

        if (response.startsWith("ZONES:")) {
            String data = response.substring(6);
            if (!data.isEmpty()) {
                String[] zoneArray = data.split(",");
                for (String zone : zoneArray) {
                    zones.add(zone.trim());
                }
            }
        }

        return zones;
    }

    public static List<DRSRecord> getRecords(String zoneName) throws IOException {
        String response = sendCommand("GET_RECORDS:" + zoneName);
        List<DRSRecord> records = new ArrayList<>();

        if (response.startsWith("RECORDS:")) {
            String data = response.substring(8);
            if (!data.isEmpty()) {
                String[] recordArray = data.split(",");
                for (String recordStr : recordArray) {
                    String[] parts = recordStr.split("\\|");
                    if (parts.length == 5) {
                        DRSRecord record = new DRSRecord(
                                parts[0],
                                getTypeName(Integer.parseInt(parts[1])),
                                getClassName(Integer.parseInt(parts[2])),
                                Integer.parseInt(parts[3]),
                                parts[4]);
                        records.add(record);
                    }
                }
            }
        }

        return records;
    }

    public static boolean saveData() throws IOException {
        String response = sendCommand("SAVE");
        return response.startsWith("OK");
    }

    public static boolean loadData() throws IOException {
        String response = sendCommand("LOAD");
        return response.startsWith("OK");
    }

    private static String getTypeNumber(String type) {
        switch (type) {
            case "A":
                return "1";
            case "AAAA":
                return "28";
            case "CNAME":
                return "5";
            case "MX":
                return "15";
            case "TXT":
                return "16";
            case "NS":
                return "2";
            case "SOA":
                return "6";
            default:
                return "1";
        }
    }

    private static String getTypeName(int type) {
        switch (type) {
            case 1:
                return "A";
            case 28:
                return "AAAA";
            case 5:
                return "CNAME";
            case 15:
                return "MX";
            case 16:
                return "TXT";
            case 2:
                return "NS";
            case 6:
                return "SOA";
            default:
                return "A";
        }
    }

    private static String getClassNumber(String dnsClass) {
        switch (dnsClass) {
            case "IN":
                return "1";
            case "CH":
                return "3";
            case "HS":
                return "4";
            case "ANY":
                return "255";
            default:
                return "1";
        }
    }

    private static String getClassName(int dnsClass) {
        switch (dnsClass) {
            case 1:
                return "IN";
            case 3:
                return "CH";
            case 4:
                return "HS";
            case 255:
                return "ANY";
            default:
                return "IN";
        }
    }
}
