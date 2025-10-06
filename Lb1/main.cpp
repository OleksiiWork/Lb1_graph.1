
#include <QCoreApplication>
#include <QFile>
#include <QTextStream>
#include <QDebug>
#include <QMap>
#include <QSet>
#include <QQueue>
#include <QStack>
#include <QRegularExpression>
#include <algorithm>

//Шляхи
const QString INPUT_PATH  = "C:/Users/User/OneDrive/Desktop/Учеба/Qt projects/Lab_1/Lb1/graph imput.txt";
const QString OUTPUT_PATH = "C:/Users/User/OneDrive/Desktop/Учеба/Qt projects/Lab_1/Lb1/output.txt";

//Вершини(впорядковані)
using AdjMap = QMap<int, QSet<int>>;

//Читання графа з файлу
bool readEdges(const QString &path, AdjMap &adj, QString &errMsg) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        errMsg = QString("Can't open file '%1' for reading: %2")
                     .arg(path, file.errorString());
        return false;
    }

    QTextStream in(&file);

    int lineNo = 0;
    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        ++lineNo;
        if (line.isEmpty() || line.startsWith('#')) continue; //ігнор зайвого

        QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
        if (parts.size() < 2) continue;

        bool ok1 = false, ok2 = false;
        int u = parts[0].toInt(&ok1);
        int v = parts[1].toInt(&ok2);
        if (ok1 && ok2) {
            adj[u].insert(v);
            adj[v].insert(u);
        }
    }
    file.close();
    return true;
}

//Обхід у ширину (BFS)
QList<int> bfs(const AdjMap &adj, int start) {
    QList<int> order;
    if (!adj.contains(start)) return order;

    QSet<int> visited;
    QQueue<int> q;
    visited.insert(start);
    q.enqueue(start);

    while (!q.isEmpty()) {
        int u = q.dequeue();
        order.append(u);
        QList<int> neigh = adj[u].values();
        std::sort(neigh.begin(), neigh.end());
        for (int v : neigh)
            if (!visited.contains(v)) {
                visited.insert(v);
                q.enqueue(v);
            }
    }
    return order;
}

//Обхід у глибину (DFS)
QList<int> dfs(const AdjMap &adj, int start) {
    QList<int> order;
    if (!adj.contains(start)) return order;

    QSet<int> visited;
    QStack<int> st;
    st.push(start);

    while (!st.isEmpty()) {
        int u = st.pop();
        if (visited.contains(u)) continue;
        visited.insert(u);
        order.append(u);

        QList<int> neigh = adj[u].values();
        std::sort(neigh.begin(), neigh.end(), std::greater<int>());
        for (int v : neigh)
            if (!visited.contains(v)) st.push(v);
    }
    return order;
}

//Пошук компонентів зв’язності
QList<QList<int>> findConnectedComponents(const AdjMap &adj) {
    QList<QList<int>> components;
    QSet<int> visited;
    QList<int> vertices = adj.keys();
    std::sort(vertices.begin(), vertices.end());

    for (int v : vertices) {
        if (visited.contains(v)) continue;

        QQueue<int> q;
        q.enqueue(v);
        visited.insert(v);

        QList<int> comp;
        while (!q.isEmpty()) {
            int u = q.dequeue();
            comp.append(u);
            for (int nb : adj[u]) {
                if (!visited.contains(nb)) {
                    visited.insert(nb);
                    q.enqueue(nb);
                }
            }
        }
        std::sort(comp.begin(), comp.end());
        components.append(comp);
    }
    return components;
}

//Запис компонент у файл
bool writeComponents(const QString &path, const QList<QList<int>> &components, QString &errMsg) {
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        errMsg = QString("Can't open file '%1' for writing: %2").arg(path, file.errorString());
        return false;
    }

    QTextStream out(&file);
#if QT_VERSION_MAJOR >= 6
    out.setEncoding(QStringConverter::Utf8);
#endif

    for (int i = 0; i < components.size(); ++i) {
        const QList<int> &comp = components[i];
        out << "Component " << (i + 1) << ": ";
        for (int j = 0; j < comp.size(); ++j) {
            out << comp[j];
            if (j + 1 < comp.size()) out << " ";
        }
        out << Qt::endl;
    }
    file.close();
    return true;
}

//Основна функція
int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);

    AdjMap adj;
    QString err;
    if (!readEdges(INPUT_PATH, adj, err)) {
        qCritical() << err;
        return 1;
    }

    if (adj.isEmpty()) {
        qWarning() << "Graph empty!";
        return 0;
    }

    QTextStream in(stdin);
    QTextStream out(stdout);

    //Меню вибору алгоритму
    out << "Take graph path:" << Qt::endl;
    out << "1: Width (BFS)" << Qt::endl;
    out << "2: Depth (DFS)" << Qt::endl;
    out << "Your choice: ";
    out.flush();

    QString choiceStr = in.readLine().trimmed();
    int choice = choiceStr.toInt();

    QString algorithm = (choice == 2 ? "dfs" : "bfs");

    //Вибір стартової вершини
    out << "Start point number: ";
    out.flush();
    QString startStr = in.readLine().trimmed();
    bool ok = false;
    int startVertex = startStr.toInt(&ok);
    if (!ok || !adj.contains(startVertex)) {
        QList<int> verts = adj.keys();
        std::sort(verts.begin(), verts.end());
        startVertex = verts.first();
        out << "Wrong input, try again: " << startVertex << Qt::endl;
    }

    //Виконання вибраного алгоритму
    QList<int> order;
    if (algorithm == "dfs") {
        order = dfs(adj, startVertex);
        out << "\nDFS path " << startVertex << ": ";
    } else {
        order = bfs(adj, startVertex);
        out << "\nBFS path " << startVertex << ": ";
    }

    for (int v : order)
        out << v << " ";
    out << Qt::endl;

    //Знаходження компоненту зв’язності
    QList<QList<int>> components = findConnectedComponents(adj);
    if (!writeComponents(OUTPUT_PATH, components, err)) {
        qCritical() << err;
        return 2;
    } else {
        out << "\nSaved " << components.size() << " component(s) in a file " << OUTPUT_PATH << Qt::endl;
    }

    return 0;
}



