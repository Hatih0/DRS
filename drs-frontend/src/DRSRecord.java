import java.io.Serializable;

public class DRSRecord implements Serializable {
    public String name;
    public String type;
    public String dnsClass;
    public int ttl;
    public String value;
    public int priority;

    public DRSRecord(String name, String type, String dnsClass, int ttl, String value) {
        this.name = name;
        this.type = type;
        this.dnsClass = dnsClass;
        this.ttl = ttl;
        this.value = value;
        this.priority = 0;
    }

    @Override
    public String toString() {
        return String.format("%s (%s) -> %s", name, type, value);
    }
}
