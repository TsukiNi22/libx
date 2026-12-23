// Adds what the manifests of the libraries (.aar) declare to the manifest of the application, run by build_apk.sh:
// java MergeManifest.java <manifest of the application> <application id> <min sdk> <manifest of a library>...
import java.io.File;
import javax.xml.parsers.DocumentBuilderFactory;
import javax.xml.transform.TransformerFactory;
import javax.xml.transform.dom.DOMSource;
import javax.xml.transform.stream.StreamResult;
import org.w3c.dom.Document;
import org.w3c.dom.Element;
import org.w3c.dom.NamedNodeMap;
import org.w3c.dom.Node;

public final class MergeManifest {
    private static final String ANDROID = "http://schemas.android.com/apk/res/android";
    private static final String TOOLS = "http://schemas.android.com/tools";

    private final Document _app;
    private final String _id;
    private final int _minSdk;
    private String _package = ""; // of the library being merged
    private String _library = ""; // its file, for the messages

    private MergeManifest(Document app, String id, int minSdk) {
        this._app = app;
        this._id = id;
        this._minSdk = minSdk;
    }

    private static Element child(Element parent, String tag, String name) {
        for (Node node = parent.getFirstChild(); node != null; node = node.getNextSibling()) {
            if (!(node instanceof Element) || !((Element) node).getTagName().equals(tag)) continue;
            if (name.isEmpty() || ((Element) node).getAttributeNS(ANDROID, "name").equals(name)) return (Element) node;
        }
        return null;
    }

    // ${applicationId}, the names relative to the package of the library, the attributes only meant for Gradle
    private void adapt(Element element) {
        NamedNodeMap attributes = element.getAttributes();

        for (int i = attributes.getLength() - 1; i >= 0; --i) {
            Node attribute = attributes.item(i);

            if (TOOLS.equals(attribute.getNamespaceURI())) {
                element.removeAttributeNS(TOOLS, attribute.getLocalName());
                continue;
            }
            String value = attribute.getNodeValue().replace("${applicationId}", this._id);

            if (value.contains("${")) throw new IllegalStateException("unknown placeholder " + value + " in " + this._library);
            attribute.setNodeValue(value);
        }
        if (element.getTagName().matches("activity|activity-alias|service|receiver|provider")) {
            for (String key: new String[]{"name", "targetActivity"}) {
                String name = element.getAttributeNS(ANDROID, key);

                if (name.startsWith(".")) element.setAttributeNS(ANDROID, "android:" + key, this._package + name);
                else if (!name.isEmpty() && name.indexOf('.') < 0) element.setAttributeNS(ANDROID, "android:" + key, this._package + "." + name);
            }
        }
        for (Node node = element.getFirstChild(); node != null; node = node.getNextSibling())
            if (node instanceof Element) this.adapt((Element) node);
    }

    // The elements of one of the library, after those of the application: what the application declares wins
    private void append(Element from, Element to) {
        for (Node node = from.getFirstChild(); node != null; node = node.getNextSibling()) {
            if (!(node instanceof Element)) continue;

            Element element = (Element) this._app.importNode(node, true);

            this.adapt(element);

            String name = element.getAttributeNS(ANDROID, "name");

            if (name.isEmpty() || child(to, element.getTagName(), name) == null) to.appendChild(element);
        }
    }

    private void warn(String what) {
        System.err.println("build_apk: AARS: " + what + " of " + this._library + " is not merged");
    }

    private void merge(Document library, String file) {
        Element root = this._app.getDocumentElement();

        this._library = file;
        this._package = library.getDocumentElement().getAttribute("package");
        for (Node node = library.getDocumentElement().getFirstChild(); node != null; node = node.getNextSibling()) {
            if (!(node instanceof Element)) continue;

            Element element = (Element) node;
            String tag = element.getTagName();
            String name = element.getAttributeNS(ANDROID, "name");

            if (tag.equals("uses-sdk")) {
                String min = element.getAttributeNS(ANDROID, "minSdkVersion");

                if (!min.isEmpty() && Integer.parseInt(min) > this._minSdk) throw new IllegalStateException(file + " needs MIN_SDK " + min);
            } else if (tag.equals("application")) {
                this.append(element, child(root, "application", ""));
            } else if (tag.equals("queries")) {
                Element queries = child(root, "queries", "");

                if (queries == null) {
                    queries = this._app.createElement("queries");
                    root.insertBefore(queries, child(root, "application", ""));
                }
                this.append(element, queries);
            } else if (tag.startsWith("uses-permission")) {
                // The permissions stay the choice of the application
                if (child(root, "uses-permission", name) == null) this.warn("the permission " + name + " (PERMISSIONS of app.conf)");
            } else {
                this.warn("<" + tag + " " + name + ">");
            }
        }
    }

    public static void main(String[] arguments) {
        try {
            DocumentBuilderFactory factory = DocumentBuilderFactory.newInstance();

            factory.setNamespaceAware(true);
            factory.setFeature("http://apache.org/xml/features/disallow-doctype-decl", true); // no external entity

            File target = new File(arguments[0]);
            Document app = factory.newDocumentBuilder().parse(target);
            MergeManifest merger = new MergeManifest(app, arguments[1], Integer.parseInt(arguments[2]));

            for (int i = 3; i < arguments.length; ++i)
                merger.merge(factory.newDocumentBuilder().parse(new File(arguments[i])), arguments[i]);
            TransformerFactory.newInstance().newTransformer().transform(new DOMSource(app), new StreamResult(target));
        } catch (Exception e) {
            System.err.println("build_apk: AARS: " + e.getMessage());
            System.exit(1);
        }
    }
}
