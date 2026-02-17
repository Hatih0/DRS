import java.awt.*;
import java.awt.event.*;
import java.awt.geom.*;
import java.io.*;
import java.util.*;
import javax.swing.*;
import javax.swing.border.*;
import javax.swing.plaf.basic.*;
import javax.swing.table.*;

public class DRSManagerGUI extends JFrame {

    // ─── COLOR PALETTE (Dark Futuristic) ─────────────────────────────
    static final Color BG_DARK       = new Color(13, 17, 23);
    static final Color BG_PANEL      = new Color(22, 27, 34);
    static final Color BG_CARD       = new Color(30, 37, 46);
    static final Color BG_INPUT      = new Color(38, 46, 56);
    static final Color BG_HOVER      = new Color(48, 56, 68);
    static final Color BORDER_DIM    = new Color(48, 54, 61);
    static final Color BORDER_FOCUS  = new Color(99, 102, 241);
    static final Color TEXT_PRIMARY  = new Color(230, 237, 243);
    static final Color TEXT_SECONDARY= new Color(139, 148, 158);
    static final Color TEXT_MUTED    = new Color(110, 118, 129);
    static final Color ACCENT_BLUE   = new Color(99, 102, 241);
    static final Color ACCENT_CYAN   = new Color(6, 182, 212);
    static final Color ACCENT_GREEN  = new Color(16, 185, 129);
    static final Color ACCENT_RED    = new Color(239, 68, 68);
    static final Color ACCENT_AMBER  = new Color(245, 158, 11);
    static final Color ACCENT_PURPLE = new Color(139, 92, 246);
    static final Color TABLE_ROW_ALT = new Color(26, 32, 40);
    static final Color TABLE_SEL     = new Color(56, 58, 120);

    private JTabbedPane tabbedPane;
    private JTable zonesTable, recordsTable;
    private DefaultTableModel zonesModel, recordsModel;
    private JTextField zoneNameField, recordNameField, recordValueField, recordTTLField;
    private JComboBox<String> recordTypeCombo, recordClassCombo, zoneCombo;
    private java.util.Map<String, java.util.List<DRSRecord>> zones;
    private JLabel connectionStatusLabel;
    private JPanel statusDot;

    public DRSManagerGUI() {
        zones = new HashMap<>();
        initializeUI();
        loadZonesFromServer();
    }

    // ─── THEME SETUP ─────────────────────────────────────────────────
    private static void setupDarkTheme() {
        UIManager.put("Panel.background", BG_PANEL);
        UIManager.put("OptionPane.background", BG_CARD);
        UIManager.put("OptionPane.messageForeground", TEXT_PRIMARY);
        UIManager.put("Button.background", BG_INPUT);
        UIManager.put("Button.foreground", TEXT_PRIMARY);
        UIManager.put("Label.foreground", TEXT_PRIMARY);
        UIManager.put("TextField.background", BG_INPUT);
        UIManager.put("TextField.foreground", TEXT_PRIMARY);
        UIManager.put("TextField.caretForeground", ACCENT_CYAN);
        UIManager.put("ComboBox.background", BG_INPUT);
        UIManager.put("ComboBox.foreground", TEXT_PRIMARY);
        UIManager.put("ComboBox.selectionBackground", ACCENT_BLUE);
        UIManager.put("ComboBox.selectionForeground", TEXT_PRIMARY);
        UIManager.put("TextArea.background", BG_INPUT);
        UIManager.put("TextArea.foreground", TEXT_PRIMARY);
        UIManager.put("ScrollPane.background", BG_PANEL);
        UIManager.put("Viewport.background", BG_PANEL);
        UIManager.put("Table.background", BG_PANEL);
        UIManager.put("Table.foreground", TEXT_PRIMARY);
        UIManager.put("Table.gridColor", BORDER_DIM);
        UIManager.put("Table.selectionBackground", TABLE_SEL);
        UIManager.put("Table.selectionForeground", TEXT_PRIMARY);
        UIManager.put("TableHeader.background", BG_CARD);
        UIManager.put("TableHeader.foreground", TEXT_SECONDARY);
        UIManager.put("ScrollBar.thumb", BG_HOVER);
        UIManager.put("ScrollBar.track", BG_PANEL);
        UIManager.put("TitledBorder.titleColor", TEXT_SECONDARY);
        UIManager.put("FileChooser.background", BG_PANEL);
        UIManager.put("FileChooser.foreground", TEXT_PRIMARY);
        UIManager.put("List.background", BG_PANEL);
        UIManager.put("List.foreground", TEXT_PRIMARY);
        UIManager.put("List.selectionBackground", ACCENT_BLUE);
    }

    // ─── STYLED BUTTON FACTORY ───────────────────────────────────────
    private static JButton createStyledButton(String text, Color accentColor) {
        JButton btn = new JButton(text) {
            @Override
            protected void paintComponent(Graphics g) {
                Graphics2D g2 = (Graphics2D) g.create();
                g2.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON);
                Color bg = getModel().isRollover() ? accentColor : accentColor.darker().darker();
                if (getModel().isPressed()) bg = accentColor.brighter();
                g2.setColor(bg);
                g2.fill(new RoundRectangle2D.Double(0, 0, getWidth(), getHeight(), 12, 12));
                g2.setColor(TEXT_PRIMARY);
                FontMetrics fm = g2.getFontMetrics();
                int x = (getWidth() - fm.stringWidth(getText())) / 2;
                int y = (getHeight() + fm.getAscent() - fm.getDescent()) / 2;
                g2.drawString(getText(), x, y);
                g2.dispose();
            }
        };
        btn.setFont(new Font("Segoe UI", Font.BOLD, 13));
        btn.setPreferredSize(new Dimension(160, 38));
        btn.setFocusPainted(false);
        btn.setBorderPainted(false);
        btn.setContentAreaFilled(false);
        btn.setOpaque(false);
        btn.setCursor(Cursor.getPredefinedCursor(Cursor.HAND_CURSOR));
        return btn;
    }

    // ─── STYLED TEXT FIELD ───────────────────────────────────────────
    private static JTextField createStyledField(int columns) {
        JTextField field = new JTextField(columns);
        field.setFont(new Font("Segoe UI", Font.PLAIN, 14));
        field.setBackground(BG_INPUT);
        field.setForeground(TEXT_PRIMARY);
        field.setCaretColor(ACCENT_CYAN);
        field.setBorder(BorderFactory.createCompoundBorder(
            new LineBorder(BORDER_DIM, 1, true),
            BorderFactory.createEmptyBorder(8, 12, 8, 12)
        ));
        field.addFocusListener(new FocusAdapter() {
            @Override public void focusGained(FocusEvent e) {
                field.setBorder(BorderFactory.createCompoundBorder(
                    new LineBorder(BORDER_FOCUS, 2, true),
                    BorderFactory.createEmptyBorder(7, 11, 7, 11)
                ));
            }
            @Override public void focusLost(FocusEvent e) {
                field.setBorder(BorderFactory.createCompoundBorder(
                    new LineBorder(BORDER_DIM, 1, true),
                    BorderFactory.createEmptyBorder(8, 12, 8, 12)
                ));
            }
        });
        return field;
    }

    // ─── STYLED COMBO BOX ────────────────────────────────────────────
    private static JComboBox<String> createStyledCombo(String[] items) {
        JComboBox<String> combo = new JComboBox<>(items);
        combo.setFont(new Font("Segoe UI", Font.PLAIN, 13));
        combo.setBackground(BG_INPUT);
        combo.setForeground(TEXT_PRIMARY);
        combo.setBorder(new LineBorder(BORDER_DIM, 1, true));
        combo.setRenderer(new DefaultListCellRenderer() {
            @Override
            public Component getListCellRendererComponent(JList<?> list, Object value, int index, boolean isSelected, boolean cellHasFocus) {
                super.getListCellRendererComponent(list, value, index, isSelected, cellHasFocus);
                setBackground(isSelected ? ACCENT_BLUE : BG_INPUT);
                setForeground(TEXT_PRIMARY);
                setBorder(BorderFactory.createEmptyBorder(6, 10, 6, 10));
                return this;
            }
        });
        return combo;
    }

    private static JComboBox<String> createStyledCombo() {
        return createStyledCombo(new String[]{});
    }

    // ─── STYLED LABEL ────────────────────────────────────────────────
    private static JLabel createLabel(String text) {
        JLabel lbl = new JLabel(text);
        lbl.setFont(new Font("Segoe UI", Font.PLAIN, 13));
        lbl.setForeground(TEXT_SECONDARY);
        return lbl;
    }

    private static JLabel createSectionTitle(String text) {
        JLabel lbl = new JLabel(text);
        lbl.setFont(new Font("Segoe UI", Font.BOLD, 11));
        lbl.setForeground(TEXT_MUTED);
        lbl.setBorder(BorderFactory.createEmptyBorder(0, 4, 8, 0));
        return lbl;
    }

    // ─── STYLED TABLE ────────────────────────────────────────────────
    private static void styleTable(JTable table) {
        table.setFont(new Font("JetBrains Mono, Consolas, Monospaced", Font.PLAIN, 13));
        table.setBackground(BG_PANEL);
        table.setForeground(TEXT_PRIMARY);
        table.setGridColor(new Color(40, 48, 58));
        table.setSelectionBackground(TABLE_SEL);
        table.setSelectionForeground(TEXT_PRIMARY);
        table.setRowHeight(36);
        table.setShowHorizontalLines(true);
        table.setShowVerticalLines(false);
        table.setIntercellSpacing(new Dimension(0, 1));
        table.setFillsViewportHeight(true);
        table.setBorder(null);

        // Header style
        JTableHeader header = table.getTableHeader();
        header.setBackground(BG_CARD);
        header.setForeground(TEXT_MUTED);
        header.setFont(new Font("Segoe UI", Font.BOLD, 11));
        header.setBorder(new MatteBorder(0, 0, 2, 0, BORDER_DIM));
        header.setPreferredSize(new Dimension(header.getWidth(), 40));
        header.setDefaultRenderer(new DefaultTableCellRenderer() {
            @Override
            public Component getTableCellRendererComponent(JTable t, Object value, boolean isSelected, boolean hasFocus, int row, int column) {
                super.getTableCellRendererComponent(t, value, isSelected, hasFocus, row, column);
                setBackground(BG_CARD);
                setForeground(TEXT_MUTED);
                setFont(new Font("Segoe UI", Font.BOLD, 11));
                setBorder(BorderFactory.createCompoundBorder(
                    new MatteBorder(0, 0, 2, 0, BORDER_DIM),
                    BorderFactory.createEmptyBorder(4, 12, 4, 12)
                ));
                setHorizontalAlignment(SwingConstants.LEFT);
                return this;
            }
        });

        // Alternating row renderer
        table.setDefaultRenderer(Object.class, new DefaultTableCellRenderer() {
            @Override
            public Component getTableCellRendererComponent(JTable t, Object value, boolean isSelected, boolean hasFocus, int row, int column) {
                super.getTableCellRendererComponent(t, value, isSelected, hasFocus, row, column);
                if (isSelected) {
                    setBackground(TABLE_SEL);
                    setForeground(TEXT_PRIMARY);
                } else {
                    setBackground(row % 2 == 0 ? BG_PANEL : TABLE_ROW_ALT);
                    setForeground(TEXT_PRIMARY);
                }
                setBorder(BorderFactory.createEmptyBorder(4, 12, 4, 12));
                setFont(new Font("Segoe UI", Font.PLAIN, 13));
                return this;
            }
        });
    }

    private static JScrollPane createStyledScrollPane(JTable table) {
        JScrollPane sp = new JScrollPane(table);
        sp.setBorder(new LineBorder(BORDER_DIM, 1, true));
        sp.getViewport().setBackground(BG_PANEL);
        sp.setBackground(BG_PANEL);
        return sp;
    }

    // ─── CARD PANEL ──────────────────────────────────────────────────
    private static JPanel createCard() {
        JPanel card = new JPanel() {
            @Override
            protected void paintComponent(Graphics g) {
                Graphics2D g2 = (Graphics2D) g.create();
                g2.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON);
                g2.setColor(BG_CARD);
                g2.fill(new RoundRectangle2D.Double(0, 0, getWidth(), getHeight(), 16, 16));
                g2.setColor(BORDER_DIM);
                g2.draw(new RoundRectangle2D.Double(0, 0, getWidth()-1, getHeight()-1, 16, 16));
                g2.dispose();
            }
        };
        card.setOpaque(false);
        return card;
    }

    // ─── MAIN UI INIT ────────────────────────────────────────────────
    private void initializeUI() {
        setTitle("DRS Manager");
        setSize(1050, 750);
        setMinimumSize(new Dimension(800, 600));
        setDefaultCloseOperation(JFrame.EXIT_ON_CLOSE);
        setLocationRelativeTo(null);
        getContentPane().setBackground(BG_DARK);

        // Main layout
        JPanel mainPanel = new JPanel(new BorderLayout(0, 0));
        mainPanel.setBackground(BG_DARK);

        // ─── HEADER BAR ──────────────────────
        JPanel headerBar = new JPanel(new BorderLayout()) {
            @Override
            protected void paintComponent(Graphics g) {
                Graphics2D g2 = (Graphics2D) g.create();
                GradientPaint gp = new GradientPaint(0, 0, new Color(30, 27, 75), getWidth(), 0, new Color(15, 23, 42));
                g2.setPaint(gp);
                g2.fillRect(0, 0, getWidth(), getHeight());
                // Bottom accent line
                GradientPaint lineGp = new GradientPaint(0, 0, ACCENT_BLUE, getWidth(), 0, ACCENT_CYAN);
                g2.setPaint(lineGp);
                g2.fillRect(0, getHeight()-2, getWidth(), 2);
                g2.dispose();
            }
        };
        headerBar.setPreferredSize(new Dimension(0, 60));
        headerBar.setBorder(BorderFactory.createEmptyBorder(0, 24, 0, 24));

        // Logo + Title
        JPanel titlePanel = new JPanel(new FlowLayout(FlowLayout.LEFT, 12, 0));
        titlePanel.setOpaque(false);
        JLabel logoLabel = new JLabel("\u25C6") {
            @Override
            protected void paintComponent(Graphics g) {
                Graphics2D g2 = (Graphics2D) g.create();
                g2.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON);
                GradientPaint gp = new GradientPaint(0, 0, ACCENT_BLUE, getWidth(), getHeight(), ACCENT_CYAN);
                g2.setPaint(gp);
                g2.fill(new RoundRectangle2D.Double(2, 12, 32, 32, 10, 10));
                g2.setColor(Color.WHITE);
                g2.setFont(new Font("Segoe UI", Font.BOLD, 18));
                g2.drawString("D", 10, 34);
                g2.dispose();
            }
        };
        logoLabel.setPreferredSize(new Dimension(36, 56));

        JLabel titleLabel = new JLabel("DRS Manager");
        titleLabel.setFont(new Font("Segoe UI", Font.BOLD, 20));
        titleLabel.setForeground(TEXT_PRIMARY);

        JLabel subtitleLabel = new JLabel("  Distributed Resource System");
        subtitleLabel.setFont(new Font("Segoe UI", Font.PLAIN, 12));
        subtitleLabel.setForeground(TEXT_MUTED);

        titlePanel.add(logoLabel);
        titlePanel.add(titleLabel);
        titlePanel.add(subtitleLabel);
        headerBar.add(titlePanel, BorderLayout.WEST);

        // Connection status
        JPanel statusPanel = new JPanel(new FlowLayout(FlowLayout.RIGHT, 8, 18));
        statusPanel.setOpaque(false);
        statusDot = new JPanel() {
            @Override
            protected void paintComponent(Graphics g) {
                Graphics2D g2 = (Graphics2D) g.create();
                g2.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON);
                g2.setColor(getBackground());
                g2.fillOval(2, 2, 10, 10);
                // Glow
                g2.setColor(new Color(getBackground().getRed(), getBackground().getGreen(), getBackground().getBlue(), 60));
                g2.fillOval(0, 0, 14, 14);
                g2.dispose();
            }
        };
        statusDot.setPreferredSize(new Dimension(14, 14));
        statusDot.setOpaque(false);
        statusDot.setBackground(ACCENT_AMBER);

        connectionStatusLabel = new JLabel("Checking...");
        connectionStatusLabel.setFont(new Font("Segoe UI", Font.PLAIN, 12));
        connectionStatusLabel.setForeground(TEXT_SECONDARY);

        statusPanel.add(statusDot);
        statusPanel.add(connectionStatusLabel);
        headerBar.add(statusPanel, BorderLayout.EAST);

        mainPanel.add(headerBar, BorderLayout.NORTH);

        // ─── TABBED PANE ─────────────────────
        tabbedPane = new JTabbedPane(JTabbedPane.LEFT);
        tabbedPane.setBackground(BG_DARK);
        tabbedPane.setForeground(TEXT_PRIMARY);
        tabbedPane.setFont(new Font("Segoe UI", Font.BOLD, 13));
        tabbedPane.setBorder(null);
        tabbedPane.setUI(new BasicTabbedPaneUI() {
            @Override
            protected void installDefaults() {
                super.installDefaults();
                tabAreaInsets = new Insets(8, 0, 0, 0);
                tabInsets = new Insets(14, 20, 14, 24);
                contentBorderInsets = new Insets(0, 0, 0, 0);
                selectedTabPadInsets = new Insets(0, 0, 0, 0);
            }

            @Override
            protected void paintTabBackground(Graphics g, int tabPlacement, int tabIndex, int x, int y, int w, int h, boolean isSelected) {
                Graphics2D g2 = (Graphics2D) g.create();
                g2.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON);
                if (isSelected) {
                    g2.setColor(BG_CARD);
                    g2.fill(new RoundRectangle2D.Double(x+4, y, w-8, h, 12, 12));
                    // Left accent bar
                    g2.setColor(ACCENT_BLUE);
                    g2.fill(new RoundRectangle2D.Double(x+4, y+6, 3, h-12, 2, 2));
                } else if (getRolloverTab() == tabIndex) {
                    g2.setColor(new Color(35, 42, 52));
                    g2.fill(new RoundRectangle2D.Double(x+4, y, w-8, h, 12, 12));
                }
                g2.dispose();
            }

            @Override
            protected void paintTabBorder(Graphics g, int tabPlacement, int tabIndex, int x, int y, int w, int h, boolean isSelected) { }

            @Override
            protected void paintContentBorder(Graphics g, int tabPlacement, int selectedIndex) {
                // Subtle left border
                g.setColor(BORDER_DIM);
                Rectangle bounds = tabPane.getBoundsAt(0);
                int xOffset = bounds.x + bounds.width + 8;
                g.drawLine(xOffset, 0, xOffset, tabPane.getHeight());
            }

            @Override
            protected void paintFocusIndicator(Graphics g, int tabPlacement, Rectangle[] rects, int tabIndex, Rectangle iconRect, Rectangle textRect, boolean isSelected) { }

            @Override
            protected int calculateTabAreaWidth(int tabPlacement, int runCount, int maxTabWidth) {
                return 180;
            }

            @Override
            protected Insets getTabAreaInsets(int tabPlacement) {
                return new Insets(8, 0, 0, 8);
            }
        });

        // Tab icons via HTML labels
        String[] tabNames = {
            "\u2302  Zones",
            "\u2630  Records",
            "\u2601  Web Server",
            "\u2696  Load Balancer",
            "\u2699  Settings"
        };
        Color[] tabAccents = { ACCENT_BLUE, ACCENT_CYAN, ACCENT_GREEN, ACCENT_PURPLE, ACCENT_AMBER };

        tabbedPane.addTab(tabNames[0], createZonePanel());
        tabbedPane.addTab(tabNames[1], createRecordPanel());
        tabbedPane.addTab(tabNames[2], createWebPanel());
        tabbedPane.addTab(tabNames[3], createLoadBalancerPanel());
        tabbedPane.addTab(tabNames[4], createSettingsPanel());

        mainPanel.add(tabbedPane, BorderLayout.CENTER);

        // ─── FOOTER ─────────────────────────
        JPanel footer = new JPanel(new BorderLayout());
        footer.setBackground(new Color(10, 13, 18));
        footer.setPreferredSize(new Dimension(0, 30));
        footer.setBorder(BorderFactory.createCompoundBorder(
            new MatteBorder(1, 0, 0, 0, BORDER_DIM),
            BorderFactory.createEmptyBorder(0, 16, 0, 16)
        ));
        JLabel footerLeft = new JLabel("DRS v2.0  \u2022  Distributed Resource System");
        footerLeft.setFont(new Font("Segoe UI", Font.PLAIN, 11));
        footerLeft.setForeground(TEXT_MUTED);
        JLabel footerRight = new JLabel("Port: 5354  \u2022  HTTP: 8080");
        footerRight.setFont(new Font("Segoe UI", Font.PLAIN, 11));
        footerRight.setForeground(TEXT_MUTED);
        footer.add(footerLeft, BorderLayout.WEST);
        footer.add(footerRight, BorderLayout.EAST);
        mainPanel.add(footer, BorderLayout.SOUTH);

        setContentPane(mainPanel);
        setVisible(true);
        checkServerConnection();
    }

    private void checkServerConnection() {
        new Thread(() -> {
            try {
                DRSClient.sendCommand("GET_ZONES");
                SwingUtilities.invokeLater(() -> {
                    connectionStatusLabel.setText("Connected");
                    connectionStatusLabel.setForeground(ACCENT_GREEN);
                    statusDot.setBackground(ACCENT_GREEN);
                    statusDot.repaint();
                });
            } catch (Exception e) {
                SwingUtilities.invokeLater(() -> {
                    connectionStatusLabel.setText("Disconnected \u2014 Start the backend first");
                    connectionStatusLabel.setForeground(ACCENT_RED);
                    statusDot.setBackground(ACCENT_RED);
                    statusDot.repaint();
                });
            }
        }).start();
    }

    // ═══════════════════════════════════════════════════════════════════
    // TAB 1: ZONES
    // ═══════════════════════════════════════════════════════════════════
    private JPanel createZonePanel() {
        JPanel panel = new JPanel(new BorderLayout(0, 16));
        panel.setBackground(BG_DARK);
        panel.setBorder(BorderFactory.createEmptyBorder(20, 24, 20, 24));

        // ─── TOP CARD: Input ─────────────────
        JPanel card = createCard();
        card.setLayout(new BorderLayout(0, 12));
        card.setBorder(BorderFactory.createEmptyBorder(20, 24, 20, 24));

        JLabel sectionLabel = createSectionTitle("CREATE / DELETE ZONE");
        card.add(sectionLabel, BorderLayout.NORTH);

        JPanel inputRow = new JPanel(new FlowLayout(FlowLayout.LEFT, 12, 0));
        inputRow.setOpaque(false);

        inputRow.add(createLabel("Zone Name"));
        zoneNameField = createStyledField(24);
        inputRow.add(zoneNameField);

        JButton createBtn = createStyledButton("\u2795  Create Zone", ACCENT_BLUE);
        createBtn.addActionListener(e -> createZone());
        inputRow.add(createBtn);

        JButton deleteBtn = createStyledButton("\u2716  Delete Zone", ACCENT_RED);
        deleteBtn.addActionListener(e -> deleteZone());
        inputRow.add(deleteBtn);

        card.add(inputRow, BorderLayout.CENTER);
        panel.add(card, BorderLayout.NORTH);

        // ─── TABLE ──────────────────────────
        String[] columnNames = { "Zone Name", "Records Count", "Active" };
        zonesModel = new DefaultTableModel(columnNames, 0);
        zonesTable = new JTable(zonesModel);
        styleTable(zonesTable);
        JScrollPane scrollPane = createStyledScrollPane(zonesTable);
        panel.add(scrollPane, BorderLayout.CENTER);

        return panel;
    }

    // ═══════════════════════════════════════════════════════════════════
    // TAB 2: RECORDS
    // ═══════════════════════════════════════════════════════════════════
    private JPanel createRecordPanel() {
        JPanel panel = new JPanel(new BorderLayout(0, 16));
        panel.setBackground(BG_DARK);
        panel.setBorder(BorderFactory.createEmptyBorder(20, 24, 20, 24));

        // ─── INPUT CARD ─────────────────────
        JPanel card = createCard();
        card.setLayout(new BorderLayout(0, 12));
        card.setBorder(BorderFactory.createEmptyBorder(20, 24, 20, 24));

        JLabel sectionLabel = createSectionTitle("ADD NEW RECORD");
        card.add(sectionLabel, BorderLayout.NORTH);

        JPanel formGrid = new JPanel(new GridBagLayout());
        formGrid.setOpaque(false);
        GridBagConstraints gbc = new GridBagConstraints();
        gbc.insets = new Insets(4, 6, 4, 6);
        gbc.fill = GridBagConstraints.HORIZONTAL;

        // Row 1
        gbc.gridx = 0; gbc.gridy = 0; gbc.weightx = 0;
        formGrid.add(createLabel("Zone"), gbc);
        gbc.gridx = 1; gbc.weightx = 1;
        zoneCombo = createStyledCombo();
        formGrid.add(zoneCombo, gbc);

        gbc.gridx = 2; gbc.weightx = 0;
        formGrid.add(createLabel("Name"), gbc);
        gbc.gridx = 3; gbc.weightx = 1;
        recordNameField = createStyledField(14);
        formGrid.add(recordNameField, gbc);

        // Row 2
        gbc.gridx = 0; gbc.gridy = 1; gbc.weightx = 0;
        formGrid.add(createLabel("Type"), gbc);
        gbc.gridx = 1; gbc.weightx = 1;
        String[] types = { "A", "AAAA", "CNAME", "MX", "TXT", "NS", "SOA" };
        recordTypeCombo = createStyledCombo(types);
        formGrid.add(recordTypeCombo, gbc);

        gbc.gridx = 2; gbc.weightx = 0;
        formGrid.add(createLabel("Class"), gbc);
        gbc.gridx = 3; gbc.weightx = 1;
        String[] classes = { "IN", "CH", "HS", "ANY" };
        recordClassCombo = createStyledCombo(classes);
        formGrid.add(recordClassCombo, gbc);

        // Row 3
        gbc.gridx = 0; gbc.gridy = 2; gbc.weightx = 0;
        formGrid.add(createLabel("Value"), gbc);
        gbc.gridx = 1; gbc.weightx = 1;
        recordValueField = createStyledField(14);
        formGrid.add(recordValueField, gbc);

        gbc.gridx = 2; gbc.weightx = 0;
        formGrid.add(createLabel("TTL"), gbc);
        gbc.gridx = 3; gbc.weightx = 1;
        recordTTLField = createStyledField(14);
        recordTTLField.setText("3600");
        formGrid.add(recordTTLField, gbc);

        card.add(formGrid, BorderLayout.CENTER);

        // Buttons row
        JPanel btnRow = new JPanel(new FlowLayout(FlowLayout.RIGHT, 10, 0));
        btnRow.setOpaque(false);
        JButton addBtn = createStyledButton("\u2795  Add Record", ACCENT_GREEN);
        addBtn.addActionListener(e -> addRecord());
        JButton deleteBtn = createStyledButton("\u2716  Delete Record", ACCENT_RED);
        deleteBtn.addActionListener(e -> deleteRecord());
        btnRow.add(addBtn);
        btnRow.add(deleteBtn);
        card.add(btnRow, BorderLayout.SOUTH);

        panel.add(card, BorderLayout.NORTH);

        // ─── TABLE ──────────────────────────
        String[] columnNames = { "Record Name", "Type", "Class", "TTL", "Value" };
        recordsModel = new DefaultTableModel(columnNames, 0);
        recordsTable = new JTable(recordsModel);
        styleTable(recordsTable);
        JScrollPane scrollPane = createStyledScrollPane(recordsTable);
        panel.add(scrollPane, BorderLayout.CENTER);

        zoneCombo.addActionListener(e -> refreshRecordsTable());

        return panel;
    }

    // ═══════════════════════════════════════════════════════════════════
    // TAB 3: WEB SERVER
    // ═══════════════════════════════════════════════════════════════════
    private JPanel createWebPanel() {
        JPanel panel = new JPanel(new BorderLayout(0, 16));
        panel.setBackground(BG_DARK);
        panel.setBorder(BorderFactory.createEmptyBorder(20, 24, 20, 24));

        JPanel card = createCard();
        card.setLayout(new BorderLayout(0, 16));
        card.setBorder(BorderFactory.createEmptyBorder(24, 24, 24, 24));

        JLabel sectionLabel = createSectionTitle("WEB SERVER CONFIGURATION");
        card.add(sectionLabel, BorderLayout.NORTH);

        JPanel form = new JPanel(new GridBagLayout());
        form.setOpaque(false);
        GridBagConstraints gbc = new GridBagConstraints();
        gbc.insets = new Insets(6, 8, 6, 8);
        gbc.fill = GridBagConstraints.HORIZONTAL;

        JComboBox<String> zoneWebCombo = createStyledCombo();
        JTextField pathField = createStyledField(30);

        gbc.gridx = 0; gbc.gridy = 0; gbc.weightx = 0;
        form.add(createLabel("Zone"), gbc);
        gbc.gridx = 1; gbc.weightx = 1; gbc.gridwidth = 2;
        form.add(zoneWebCombo, gbc);

        gbc.gridx = 0; gbc.gridy = 1; gbc.weightx = 0; gbc.gridwidth = 1;
        form.add(createLabel("Web Folder Path"), gbc);
        gbc.gridx = 1; gbc.weightx = 1;
        form.add(pathField, gbc);
        gbc.gridx = 2; gbc.weightx = 0;
        JButton browseBtn = createStyledButton("\uD83D\uDCC2  Browse", BG_HOVER);
        form.add(browseBtn, gbc);

        // Buttons
        gbc.gridx = 0; gbc.gridy = 2; gbc.gridwidth = 3;
        JPanel btnRow = new JPanel(new FlowLayout(FlowLayout.RIGHT, 10, 8));
        btnRow.setOpaque(false);
        JButton refreshBtn = createStyledButton("\u21BB  Refresh Zones", ACCENT_CYAN);
        JButton configBtn = createStyledButton("\u2714  Configure", ACCENT_GREEN);
        btnRow.add(refreshBtn);
        btnRow.add(configBtn);
        form.add(btnRow, gbc);

        card.add(form, BorderLayout.CENTER);

        // Info footer
        JPanel infoCard = createCard();
        infoCard.setLayout(new FlowLayout(FlowLayout.LEFT, 16, 12));
        infoCard.setBorder(BorderFactory.createEmptyBorder(8, 16, 8, 16));
        JLabel infoIcon = new JLabel("\u2139");
        infoIcon.setFont(new Font("Segoe UI", Font.BOLD, 16));
        infoIcon.setForeground(ACCENT_CYAN);
        JLabel infoLabel = createLabel("Web Server listens on port 8080  \u2022  HTTP/1.1  \u2022  Virtual Host based routing");
        infoCard.add(infoIcon);
        infoCard.add(infoLabel);

        // Wrapping
        JPanel wrapper = new JPanel(new BorderLayout(0, 12));
        wrapper.setOpaque(false);
        wrapper.add(card, BorderLayout.NORTH);
        wrapper.add(infoCard, BorderLayout.CENTER);
        panel.add(wrapper, BorderLayout.NORTH);

        // Event handlers
        Runnable refreshZones = () -> {
            new Thread(() -> {
                try {
                    java.util.List<String> serverZones = DRSClient.getZones();
                    SwingUtilities.invokeLater(() -> {
                        zoneWebCombo.removeAllItems();
                        for (String zone : serverZones) {
                            zoneWebCombo.addItem(zone);
                        }
                    });
                } catch (Exception ex) {
                    SwingUtilities.invokeLater(() -> JOptionPane.showMessageDialog(DRSManagerGUI.this,
                            "Error loading zones: " + ex.getMessage()));
                }
            }).start();
        };
        refreshZones.run();

        browseBtn.addActionListener(e -> {
            JFileChooser chooser = new JFileChooser();
            chooser.setFileSelectionMode(JFileChooser.DIRECTORIES_ONLY);
            int result = chooser.showOpenDialog(DRSManagerGUI.this);
            if (result == JFileChooser.APPROVE_OPTION) {
                pathField.setText(chooser.getSelectedFile().getAbsolutePath());
            }
        });

        refreshBtn.addActionListener(e -> refreshZones.run());

        configBtn.addActionListener(e -> {
            if (zoneWebCombo.getSelectedIndex() == -1) {
                JOptionPane.showMessageDialog(DRSManagerGUI.this, "Please select a zone");
                return;
            }
            String zone = zoneWebCombo.getSelectedItem().toString();
            String path = pathField.getText();
            if (path.isEmpty()) {
                JOptionPane.showMessageDialog(DRSManagerGUI.this, "Please select a folder");
                return;
            }
            try {
                String response = DRSClient.sendCommand("SET_WEB_PATH:" + zone + ":" + path);
                if (response.startsWith("OK")) {
                    JOptionPane.showMessageDialog(DRSManagerGUI.this,
                            "Zone '" + zone + "' configured to serve from:\n" + path);
                } else {
                    JOptionPane.showMessageDialog(DRSManagerGUI.this, "Error: " + response);
                }
            } catch (IOException ex) {
                JOptionPane.showMessageDialog(DRSManagerGUI.this, "Communication error: " + ex.getMessage());
            }
        });

        return panel;
    }

    // ═══════════════════════════════════════════════════════════════════
    // TAB 4: LOAD BALANCER
    // ═══════════════════════════════════════════════════════════════════
    private JPanel createLoadBalancerPanel() {
        JPanel panel = new JPanel(new BorderLayout(0, 16));
        panel.setBackground(BG_DARK);
        panel.setBorder(BorderFactory.createEmptyBorder(20, 24, 20, 24));

        // ─── Control Card ────────────────────
        JPanel controlCard = createCard();
        controlCard.setLayout(new BorderLayout(0, 8));
        controlCard.setBorder(BorderFactory.createEmptyBorder(16, 24, 16, 24));

        JLabel sectionLabel = createSectionTitle("LOAD BALANCER CONTROL");
        controlCard.add(sectionLabel, BorderLayout.NORTH);

        JPanel controlRow = new JPanel(new FlowLayout(FlowLayout.LEFT, 12, 0));
        controlRow.setOpaque(false);
        controlRow.add(createLabel("Strategy"));
        JComboBox<String> strategyCombo = createStyledCombo(
                new String[] { "ROUND_ROBIN", "LEAST_CONNECTIONS", "WEIGHTED_ROUND_ROBIN", "IP_HASH", "RANDOM" });
        controlRow.add(strategyCombo);
        JButton applyBtn = createStyledButton("\u2714  Apply Strategy", ACCENT_PURPLE);
        controlRow.add(applyBtn);
        JButton refreshBtn = createStyledButton("\u21BB  Refresh Stats", ACCENT_CYAN);
        controlRow.add(refreshBtn);
        controlCard.add(controlRow, BorderLayout.CENTER);

        panel.add(controlCard, BorderLayout.NORTH);

        // ─── Stats Table ─────────────────────
        String[] columnNames = { "Backend Server", "Port", "Status", "Active Conn.", "Total Req.",
                "Failed Req.", "Success Rate" };
        DefaultTableModel statsModel = new DefaultTableModel(columnNames, 0);
        JTable statsTable = new JTable(statsModel);
        styleTable(statsTable);
        JScrollPane scrollPane = createStyledScrollPane(statsTable);
        panel.add(scrollPane, BorderLayout.CENTER);

        // ─── Info Card ───────────────────────
        JPanel infoCard = createCard();
        infoCard.setLayout(new BorderLayout());
        infoCard.setBorder(BorderFactory.createEmptyBorder(12, 16, 12, 16));
        infoCard.setPreferredSize(new Dimension(0, 80));
        JTextArea infoText = new JTextArea(3, 50);
        infoText.setEditable(false);
        infoText.setLineWrap(true);
        infoText.setWrapStyleWord(true);
        infoText.setFont(new Font("Segoe UI", Font.PLAIN, 12));
        infoText.setBackground(BG_CARD);
        infoText.setForeground(TEXT_SECONDARY);
        infoText.setBorder(null);
        infoText.setText("Load Balancer Statistics\nStart the server with --with-lb flag to enable load balancing.");
        infoCard.add(infoText, BorderLayout.CENTER);
        panel.add(infoCard, BorderLayout.SOUTH);

        // ─── Actions ─────────────────────────
        refreshBtn.addActionListener(e -> {
            new Thread(() -> {
                try {
                    String stats = DRSClient.sendCommand("GET_LB_STATS");
                    SwingUtilities.invokeLater(() -> {
                        statsModel.setRowCount(0);
                        if (stats != null && !stats.isEmpty()) {
                            boolean inServersSection = false;
                            String[] lines = stats.split("\n");
                            StringBuilder info = new StringBuilder();
                            for (String line : lines) {
                                if (line.contains("SERVERS:")) { inServersSection = true; continue; }
                                if (line.contains("DETAILS:")) { inServersSection = false; break; }
                                if (inServersSection && line.contains("|")) {
                                    String[] parts = line.split("\\|");
                                    if (parts.length >= 7) {
                                        statsModel.addRow(new Object[]{
                                            parts[0].trim(), parts[1].trim(), parts[2].trim(),
                                            parts[3].trim(), parts[4].trim(), parts[5].trim(), parts[6].trim()
                                        });
                                    }
                                }
                                if (line.startsWith("Strategy:") || line.startsWith("Total Backend") ||
                                    line.startsWith("Healthy Servers:") || line.startsWith("Health Check")) {
                                    info.append(line).append("\n");
                                }
                            }
                            if (statsModel.getRowCount() > 0) {
                                infoText.setText("\u2705  Load Balancer Active\n\n" + info.toString());
                            } else {
                                infoText.setText("No backend servers configured.\nAdd servers with SET_LB_STRATEGY command.");
                            }
                        } else {
                            infoText.setText("No load balancer data available.\nStart the server with --with-lb flag to enable.");
                        }
                    });
                } catch (IOException ex) {
                    SwingUtilities.invokeLater(() -> infoText.setText("\u274C  Error: " + ex.getMessage()));
                }
            }).start();
        });

        applyBtn.addActionListener(e -> {
            String strategy = strategyCombo.getSelectedItem().toString();
            new Thread(() -> {
                try {
                    String response = DRSClient.sendCommand("SET_LB_STRATEGY:" + strategy);
                    SwingUtilities.invokeLater(() -> {
                        if (response.startsWith("OK")) {
                            JOptionPane.showMessageDialog(DRSManagerGUI.this,
                                    "Load Balancer strategy changed to: " + strategy);
                            refreshBtn.doClick();
                        } else {
                            JOptionPane.showMessageDialog(DRSManagerGUI.this, "Error: " + response);
                        }
                    });
                } catch (IOException ex) {
                    SwingUtilities.invokeLater(() -> JOptionPane.showMessageDialog(DRSManagerGUI.this,
                            "Communication error: " + ex.getMessage()));
                }
            }).start();
        });

        javax.swing.Timer timer = new javax.swing.Timer(5000, ev -> refreshBtn.doClick());
        timer.start();

        return panel;
    }

    // ═══════════════════════════════════════════════════════════════════
    // TAB 5: SETTINGS
    // ═══════════════════════════════════════════════════════════════════
    private JPanel createSettingsPanel() {
        JPanel panel = new JPanel(new BorderLayout(0, 16));
        panel.setBackground(BG_DARK);
        panel.setBorder(BorderFactory.createEmptyBorder(20, 24, 20, 24));

        // ─── Data Management Card ────────────
        JPanel dataCard = createCard();
        dataCard.setLayout(new BorderLayout(0, 16));
        dataCard.setBorder(BorderFactory.createEmptyBorder(24, 24, 24, 24));

        JLabel sectionLabel = createSectionTitle("DATA MANAGEMENT");
        dataCard.add(sectionLabel, BorderLayout.NORTH);

        JPanel btns = new JPanel(new FlowLayout(FlowLayout.LEFT, 12, 0));
        btns.setOpaque(false);

        JButton saveBtn = createStyledButton("\uD83D\uDCBE  Save Data", ACCENT_GREEN);
        saveBtn.addActionListener(e -> saveData());
        JButton loadBtn = createStyledButton("\uD83D\uDCC2  Load Data", ACCENT_BLUE);
        loadBtn.addActionListener(e -> loadData());
        JButton exportBtn = createStyledButton("\uD83D\uDCC4  Export JSON", ACCENT_CYAN);
        exportBtn.addActionListener(e -> exportJSON());

        btns.add(saveBtn);
        btns.add(loadBtn);
        btns.add(exportBtn);
        dataCard.add(btns, BorderLayout.CENTER);

        // ─── Server Info Card ────────────────
        JPanel infoCard = createCard();
        infoCard.setLayout(new GridLayout(4, 2, 16, 10));
        infoCard.setBorder(BorderFactory.createEmptyBorder(20, 24, 20, 24));

        infoCard.add(createLabel("Server Host"));
        JLabel hostVal = createLabel("127.0.0.1");
        hostVal.setForeground(TEXT_PRIMARY);
        hostVal.setFont(new Font("JetBrains Mono, Consolas, Monospaced", Font.PLAIN, 13));
        infoCard.add(hostVal);

        infoCard.add(createLabel("DNS Port"));
        JLabel portVal = createLabel("5354");
        portVal.setForeground(ACCENT_CYAN);
        portVal.setFont(new Font("JetBrains Mono, Consolas, Monospaced", Font.BOLD, 13));
        infoCard.add(portVal);

        infoCard.add(createLabel("HTTP Port"));
        JLabel httpVal = createLabel("8080");
        httpVal.setForeground(ACCENT_CYAN);
        httpVal.setFont(new Font("JetBrains Mono, Consolas, Monospaced", Font.BOLD, 13));
        infoCard.add(httpVal);

        infoCard.add(createLabel("Timeout"));
        JLabel timeoutVal = createLabel("5000ms");
        timeoutVal.setForeground(TEXT_PRIMARY);
        timeoutVal.setFont(new Font("JetBrains Mono, Consolas, Monospaced", Font.PLAIN, 13));
        infoCard.add(timeoutVal);

        JPanel wrapper = new JPanel(new BorderLayout(0, 16));
        wrapper.setOpaque(false);
        wrapper.add(dataCard, BorderLayout.NORTH);

        JPanel infoWrapper = new JPanel(new BorderLayout());
        infoWrapper.setOpaque(false);
        JLabel infoTitle = createSectionTitle("SERVER INFORMATION");
        infoTitle.setBorder(BorderFactory.createEmptyBorder(8, 4, 8, 0));
        infoWrapper.add(infoTitle, BorderLayout.NORTH);
        infoWrapper.add(infoCard, BorderLayout.CENTER);
        wrapper.add(infoWrapper, BorderLayout.CENTER);

        panel.add(wrapper, BorderLayout.NORTH);

        return panel;
    }

    // ═══════════════════════════════════════════════════════════════════
    // BUSINESS LOGIC (unchanged)
    // ═══════════════════════════════════════════════════════════════════

    private void createZone() {
        String zoneName = zoneNameField.getText().trim();
        if (zoneName.isEmpty()) {
            JOptionPane.showMessageDialog(this, "Please enter a zone name");
            return;
        }
        new Thread(() -> {
            try {
                if (DRSClient.createZone(zoneName)) {
                    SwingUtilities.invokeLater(() -> {
                        zoneNameField.setText("");
                        loadZonesFromServer();
                        JOptionPane.showMessageDialog(DRSManagerGUI.this, "Zone created successfully");
                    });
                } else {
                    SwingUtilities.invokeLater(
                            () -> JOptionPane.showMessageDialog(DRSManagerGUI.this, "Zone already exists"));
                }
            } catch (IOException e) {
                SwingUtilities.invokeLater(
                        () -> JOptionPane.showMessageDialog(DRSManagerGUI.this, "Error: " + e.getMessage()));
            }
        }).start();
    }

    private void deleteZone() {
        int selectedRow = zonesTable.getSelectedRow();
        if (selectedRow == -1) {
            JOptionPane.showMessageDialog(this, "Please select a zone");
            return;
        }
        String zoneName = (String) zonesModel.getValueAt(selectedRow, 0);
        new Thread(() -> {
            try {
                if (DRSClient.deleteZone(zoneName)) {
                    SwingUtilities.invokeLater(() -> {
                        loadZonesFromServer();
                        JOptionPane.showMessageDialog(DRSManagerGUI.this, "Zone deleted successfully");
                    });
                } else {
                    SwingUtilities.invokeLater(
                            () -> JOptionPane.showMessageDialog(DRSManagerGUI.this, "Error deleting zone"));
                }
            } catch (IOException e) {
                SwingUtilities.invokeLater(
                        () -> JOptionPane.showMessageDialog(DRSManagerGUI.this, "Error: " + e.getMessage()));
            }
        }).start();
    }

    private void addRecord() {
        if (zoneCombo.getSelectedIndex() == -1) {
            JOptionPane.showMessageDialog(this, "Please select a zone");
            return;
        }
        String zoneName = zoneCombo.getSelectedItem().toString();
        String name = recordNameField.getText().trim();
        String value = recordValueField.getText().trim();
        String ttlStr = recordTTLField.getText().trim();
        String type = recordTypeCombo.getSelectedItem().toString();
        String dnsClass = recordClassCombo.getSelectedItem().toString();
        if (name.isEmpty() || value.isEmpty() || ttlStr.isEmpty()) {
            JOptionPane.showMessageDialog(this, "Please fill all fields");
            return;
        }
        new Thread(() -> {
            try {
                int ttl = Integer.parseInt(ttlStr);
                if (DRSClient.addRecord(zoneName, name, type, dnsClass, ttl, value)) {
                    SwingUtilities.invokeLater(() -> {
                        recordNameField.setText("");
                        recordValueField.setText("");
                        recordTTLField.setText("3600");
                        refreshRecordsTable();
                        JOptionPane.showMessageDialog(DRSManagerGUI.this, "Record added successfully");
                    });
                } else {
                    SwingUtilities.invokeLater(
                            () -> JOptionPane.showMessageDialog(DRSManagerGUI.this, "Error adding record"));
                }
            } catch (NumberFormatException e) {
                SwingUtilities
                        .invokeLater(() -> JOptionPane.showMessageDialog(DRSManagerGUI.this, "Invalid TTL value"));
            } catch (IOException e) {
                SwingUtilities.invokeLater(
                        () -> JOptionPane.showMessageDialog(DRSManagerGUI.this, "Error: " + e.getMessage()));
            }
        }).start();
    }

    private void deleteRecord() {
        if (zoneCombo.getSelectedIndex() == -1) {
            JOptionPane.showMessageDialog(this, "Please select a zone");
            return;
        }
        int selectedRow = recordsTable.getSelectedRow();
        if (selectedRow == -1) {
            JOptionPane.showMessageDialog(this, "Please select a record");
            return;
        }
        String zoneName = zoneCombo.getSelectedItem().toString();
        String recordName = (String) recordsModel.getValueAt(selectedRow, 0);
        new Thread(() -> {
            try {
                if (DRSClient.deleteRecord(zoneName, recordName)) {
                    SwingUtilities.invokeLater(() -> {
                        refreshRecordsTable();
                        JOptionPane.showMessageDialog(DRSManagerGUI.this, "Record deleted successfully");
                    });
                } else {
                    SwingUtilities.invokeLater(
                            () -> JOptionPane.showMessageDialog(DRSManagerGUI.this, "Error deleting record"));
                }
            } catch (IOException e) {
                SwingUtilities.invokeLater(
                        () -> JOptionPane.showMessageDialog(DRSManagerGUI.this, "Error: " + e.getMessage()));
            }
        }).start();
    }

    private void loadZonesFromServer() {
        new Thread(() -> {
            try {
                java.util.List<String> serverZones = DRSClient.getZones();
                SwingUtilities.invokeLater(() -> {
                    refreshZonesTable(serverZones);
                    zoneCombo.removeAllItems();
                    for (String zone : serverZones) {
                        zoneCombo.addItem(zone);
                    }
                });
            } catch (IOException e) {
                SwingUtilities.invokeLater(() -> JOptionPane.showMessageDialog(DRSManagerGUI.this,
                        "Error loading zones: " + e.getMessage()));
            }
        }).start();
    }

    private void refreshRecordsTable() {
        if (zoneCombo.getSelectedIndex() == -1) {
            recordsModel.setRowCount(0);
            return;
        }
        String zoneName = zoneCombo.getSelectedItem().toString();
        new Thread(() -> {
            try {
                java.util.List<DRSRecord> records = DRSClient.getRecords(zoneName);
                SwingUtilities.invokeLater(() -> {
                    recordsModel.setRowCount(0);
                    for (DRSRecord record : records) {
                        recordsModel.addRow(
                                new Object[] { record.name, record.type, record.dnsClass, record.ttl, record.value });
                    }
                });
            } catch (IOException e) {
                SwingUtilities.invokeLater(() -> JOptionPane.showMessageDialog(DRSManagerGUI.this,
                        "Error loading records: " + e.getMessage()));
            }
        }).start();
    }

    private void refreshZonesTable(java.util.List<String> serverZones) {
        zonesModel.setRowCount(0);
        for (String zone : serverZones) {
            zonesModel.addRow(new Object[] { zone, 0, true });
        }
    }

    private void saveData() {
        new Thread(() -> {
            try {
                if (DRSClient.saveData()) {
                    SwingUtilities.invokeLater(
                            () -> JOptionPane.showMessageDialog(DRSManagerGUI.this, "Data saved successfully"));
                } else {
                    SwingUtilities.invokeLater(
                            () -> JOptionPane.showMessageDialog(DRSManagerGUI.this, "Failed to save data"));
                }
            } catch (IOException e) {
                SwingUtilities.invokeLater(
                        () -> JOptionPane.showMessageDialog(DRSManagerGUI.this, "Error: " + e.getMessage()));
            }
        }).start();
    }

    private void loadData() {
        new Thread(() -> {
            try {
                if (DRSClient.loadData()) {
                    SwingUtilities.invokeLater(() -> {
                        loadZonesFromServer();
                        JOptionPane.showMessageDialog(DRSManagerGUI.this, "Data loaded successfully");
                    });
                } else {
                    SwingUtilities
                            .invokeLater(() -> JOptionPane.showMessageDialog(DRSManagerGUI.this, "No data to load"));
                }
            } catch (IOException e) {
                SwingUtilities.invokeLater(
                        () -> JOptionPane.showMessageDialog(DRSManagerGUI.this, "Error: " + e.getMessage()));
            }
        }).start();
    }

    private void exportJSON() {
        JOptionPane.showMessageDialog(this, "Export feature coming soon");
    }

    public static void main(String[] args) {
        setupDarkTheme();
        SwingUtilities.invokeLater(DRSManagerGUI::new);
    }
}
