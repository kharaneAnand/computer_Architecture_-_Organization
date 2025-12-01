

#include <bits/stdc++.h>
#include <iostream>
using namespace std;

//  Register map -
unordered_map<string, int> regMap = {
    {"$zero", 0}, {"$0", 0}, {"$at", 1}, {"$v0", 2}, {"$v1", 3}, {"$a0", 4}, {"$a1", 5}, {"$a2", 6}, {"$a3", 7}, {"$t0", 8}, {"$t1", 9}, {"$t2", 10}, {"$t3", 11}, {"$t4", 12}, {"$t5", 13}, {"$t6", 14}, {"$t7", 15}, {"$s0", 16}, {"$s1", 17}, {"$s2", 18}, {"$s3", 19}, {"$s4", 20}, {"$s5", 21}, {"$s6", 22}, {"$s7", 23}, {"$t8", 24}, {"$t9", 25}, {"$k0", 26}, {"$k1", 27}, {"$gp", 28}, {"$sp", 29}, {"$fp", 30}, {"$ra", 31}};

// Opcode / funct tables -
struct InstInfo
{
    int opcode;
    int funct;
    bool isR;
};
unordered_map<string, InstInfo> instTable = {
    // R-type (opcode = 0)
    {"add", {0, 0x20, true}},
    {"addu", {0, 0x21, true}},
    {"sub", {0, 0x22, true}},
    {"and", {0, 0x24, true}},
    {"or", {0, 0x25, true}},
    {"slt", {0, 0x2A, true}},
    {"sll", {0, 0x00, true}},
    // I-type (opcode != 0)
    {"lw", {0x23, 0, false}},
    {"sw", {0x2B, 0, false}},
    {"beq", {0x04, 0, false}},
    {"addi", {0x08, 0, false}},
    // J-type
    {"j", {0x02, 0, false}}};

// Helpers
static inline string toBin(uint32_t x, int bits)
{
    string s(bits, '0');
    for (int i = bits - 1; i >= 0; --i)
    {
        s[i] = (x & 1) ? '1' : '0';
        x >>= 1;
    }
    return s;
}

string trim(const string &s)
{
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos)
        return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

vector<string> split_ws(const string &s)
{
    vector<string> out;
    string cur;
    bool inParen = false;
    for (char c : s)
    {
        if (isspace((unsigned char)c) && !inParen)
        {
            if (!cur.empty())
            {
                out.push_back(cur);
                cur.clear();
            }
        }
        else
        {
            cur.push_back(c);
            if (c == '(')
                inParen = true;
            else if (c == ')')
                inParen = false;
        }
    }
    if (!cur.empty())
        out.push_back(cur);
    return out;
}

// remove comments starting with '#'
string stripComment(const string &s)
{
    size_t p = s.find('#');
    if (p == string::npos)
        return s;
    return s.substr(0, p);
}

// parse a comma-separated list respecting parentheses
vector<string> split_commas(const string &s)
{
    vector<string> res;
    string cur;
    int level = 0;
    for (char c : s)
    {
        if (c == '(')
            level++;
        else if (c == ')')
            level--;
        if (c == ',' && level == 0)
        {
            string t = trim(cur);
            if (!t.empty())
                res.push_back(t);
            cur.clear();
        }
        else
            cur.push_back(c);
    }
    string t = trim(cur);
    if (!t.empty())
        res.push_back(t);
    return res;
}

// parse immediate possibly decimal or hex (0x)
bool parseInt(const string &s, long long &out)
{
    string t = trim(s);
    if (t.empty())
        return false;
    char *endp = nullptr;
    long long v = 0;
    if (t.size() > 2 && t[0] == '0' && (t[1] == 'x' || t[1] == 'X'))
    {
        v = strtoll(t.c_str(), &endp, 16);
    }
    else
    {
        v = strtoll(t.c_str(), &endp, 10);
    }
    if (endp && *endp == '\0')
    {
        out = v;
        return true;
    }
    return false;
}

int regNumber(const string &token)
{
    string t = token;
    // accept $t0 or $t0, or t0
    if (t.empty())
        return -1;
    if (t.back() == ',')
        t.pop_back();
    if (regMap.count(t))
        return regMap[t];
    // support numeric like $5
    if (t.size() > 1 && t[0] == '$')
    {
        string num = t.substr(1);
        try
        {
            int v = stoi(num);
            if (v >= 0 && v < 32)
                return v;
        }
        catch (...)
        {
        }
    }
    return -1;
}

//  Assembler
int main(int argc, char **argv)
{
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    // Read input lines
    vector<string> lines;
    if (argc > 1)
    {
        ifstream ifs(argv[1]);
        if (!ifs)
        {
            cerr << "Cannot open file " << argv[1] << "\n";
            return 1;
        }
        string ln;
        while (getline(ifs, ln))
            lines.push_back(ln);
    }
    else
    {
        string ln;
        while (getline(cin, ln))
            lines.push_back(ln);
    }

    // First pass: collect labels (text and data) and layout data
    bool inText = false, inData = false;
    unordered_map<string, int> textLabels;
    unordered_map<string, int> dataLabels;
    vector<pair<int, string>> textInstrs;
    int instrIndex = 0;
    int dataByteAddr = 0;

    for (size_t ln = 0; ln < lines.size(); ++ln)
    {
        string raw = lines[ln];
        string s = stripComment(raw);
        s = trim(s);
        if (s.empty())
            continue;
        // section directives
        if (s.size() >= 5 && s.substr(0, 5) == ".text")
        {
            inText = true;
            inData = false;
            continue;
        }
        else if (s.size() >= 5 && s.substr(0, 5) == ".data")
        {
            inData = true;
            inText = false;
            continue;
        }
        // label detection: foo: ...
        size_t colon = s.find(':');
        if (colon != string::npos)
        {
            string lbl = trim(s.substr(0, colon));
            string rest = trim(s.substr(colon + 1));
            if (inText)
            {
                textLabels[lbl] = instrIndex;
                if (!rest.empty())
                {
                    // rest may be an instruction; treat it as instruction
                    textInstrs.push_back({(int)ln, rest});
                    instrIndex++;
                }
            }
            else if (inData)
            {
                dataLabels[lbl] = dataByteAddr;
                if (!rest.empty())
                {
                    // rest may be directive like .word 5,6
                    string r = rest;
                    if (r.size() >= 5 && r.substr(0, 5) == ".word")
                    {
                        string args = trim(r.substr(5));
                        vector<string> vals = split_commas(args);
                        dataByteAddr += (int)vals.size() * 4;
                    }
                }
            }
            else
            {
                // label outside sections: assume text
                textLabels[lbl] = instrIndex;
                if (!rest.empty())
                {
                    textInstrs.push_back({(int)ln, rest});
                    instrIndex++;
                }
            }
            continue;
        }
        // not a label-only line
        if (inText)
        {
            // treat entire line as instruction
            textInstrs.push_back({(int)ln, s});
            instrIndex++;
        }
        else if (inData)
        {
            // data directive or bare .word
            if (s.size() >= 5 && s.substr(0, 5) == ".word")
            {
                string args = trim(s.substr(5));
                vector<string> vals = split_commas(args);
                dataByteAddr += (int)vals.size() * 4;
            }
            else
            {
                // ignore other data forms for now
            }
        }
        else
        {
            // if no section specified, assume .text by default
            textInstrs.push_back({(int)ln, s});
            instrIndex++;
        }
    }

    // second pass - converts assemble instructions into machine code
    instrIndex = 0; // used as current instruction index
    for (auto &p : textInstrs)
    {
        string instLine = p.second;
        string s = instLine;
        string t = s;
        // get mnemonic
        string mnemonic;
        {

            string tmp;
            size_t i = 0;
            while (i < t.size() && !isspace((unsigned char)t[i]))
            {
                tmp.push_back(t[i]);
                i++;
            }
            mnemonic = tmp;
            // remaining operands
            string rest = trim(t.substr(i));
            // remove potential leading commas and normalize spaces around commas
            if (!rest.empty())
            {
                // keep as is for easier parsing later
                s = mnemonic + " " + rest;
            }
            else
                s = mnemonic;
        }

        // lower-case mnemonic (but keep register names intact)
        string mlow;
        for (char c : mnemonic)
            mlow.push_back(tolower((unsigned char)c));
        mnemonic = mlow;

        // quick tokenization for operands (everything after mnemonic)
        string operands = "";
        size_t pos = s.find_first_of(" \t");
        if (pos != string::npos)
        {
            operands = trim(s.substr(pos));
        }

        // Build machine code parts
        uint32_t word = 0;
        if (instTable.find(mnemonic) == instTable.end())
        {
            cerr << "Error: unknown instruction '" << mnemonic << "' at input line " << p.first + 1 << "\n";
            return 1;
        }
        InstInfo info = instTable[mnemonic];
        if (info.isR && mnemonic != "sll")
        {

            vector<string> args = split_commas(operands);
            if (args.size() < 3)
            {
                cerr << "Error: R-type expects 3 operands at line " << p.first + 1 << ": " << s << "\n";
                return 1;
            }
            int rd = regNumber(args[0]);
            int rs = regNumber(args[1]);
            int rt = regNumber(args[2]);
            if (rd < 0 || rs < 0 || rt < 0)
            {
                cerr << "Invalid register at line " << p.first + 1 << "\n";
                return 1;
            }
            uint32_t opcode = 0;
            uint32_t shamt = 0;
            uint32_t funct = info.funct & 0x3F;

            // R-type format: opcode(6)=0 | rs(5) | rt(5) | rd(5) | shamt(5) | funct(6)
            word = (opcode << 26) | ((rs & 0x1F) << 21) | ((rt & 0x1F) << 16) | ((rd & 0x1F) << 11) | ((shamt & 0x1F) << 6) | funct;
        }
        else if (info.isR && mnemonic == "sll")
        {
            // sll $rd, $rt, shamt
            vector<string> args = split_commas(operands);
            if (args.size() < 3)
            {
                cerr << "sll needs 3 operands at line " << p.first + 1 << "\n";
                return 1;
            }
            int rd = regNumber(args[0]);
            int rt = regNumber(args[1]);
            long long sh;
            if (!parseInt(args[2], sh))
            {
                cerr << "Invalid shamt at line " << p.first + 1 << "\n";
                return 1;
            }
            if (rd < 0 || rt < 0)
            {
                cerr << "Invalid register at line " << p.first + 1 << "\n";
                return 1;
            }
            uint32_t opcode = 0;
            uint32_t rs = 0;
            uint32_t shamt = (uint32_t)sh & 0x1F;
            uint32_t funct = info.funct & 0x3F;
            word = (opcode << 26) | ((rs & 0x1F) << 21) | ((rt & 0x1F) << 16) | ((rd & 0x1F) << 11) | ((shamt & 0x1F) << 6) | funct;
        }
        else if (!info.isR && mnemonic == "j")
        {
            // j label
            string lab = trim(operands);
            if (lab.empty())
            {
                cerr << "j needs label at line " << p.first + 1 << "\n";
                return 1;
            }
            if (textLabels.find(lab) == textLabels.end())
            {
                cerr << "Unknown label '" << lab << "' for j at line " << p.first + 1 << "\n";
                return 1;
            }
            uint32_t targetIndex = (uint32_t)textLabels[lab]; // label instr index
            uint32_t opcode = info.opcode & 0x3F;
            uint32_t addr26 = targetIndex & 0x03FFFFFF;
            word = (opcode << 26) | addr26;
        }
        else if (!info.isR && (mnemonic == "lw" || mnemonic == "sw"))
        {

            vector<string> args = split_commas(operands);
            if (args.size() != 2)
            {
                cerr << "lw/sw expects 2 operands at line " << p.first + 1 << "\n";
                return 1;
            }
            int rt = regNumber(args[0]);
            string second = args[1];
            second = trim(second);
            int base = 0;
            long long imm = 0;
            bool haveBase = false;

            size_t ppar = second.find('(');
            if (ppar != string::npos)
            {

                size_t cpar = second.find(')', ppar);
                if (cpar == string::npos)
                {
                    cerr << "Malformed memory operand at line " << p.first + 1 << "\n";
                    return 1;
                }
                string offs = trim(second.substr(0, ppar));
                string baseReg = trim(second.substr(ppar + 1, cpar - ppar - 1));
                if (!parseInt(offs, imm))
                {
                    cerr << "Invalid offset at line " << p.first + 1 << "\n";
                    return 1;
                }
                base = regNumber(baseReg);
                haveBase = true;
            }
            else
            {

                string lbl = second;
                if (dataLabels.find(lbl) == dataLabels.end())
                {
                    cerr << "Unknown data label '" << lbl << "' at line " << p.first + 1 << "\n";
                    return 1;
                }
                imm = dataLabels[lbl];
                base = 0;
                haveBase = true;
            }
            if (rt < 0 || base < 0)
            {
                cerr << "Invalid register in lw/sw at line " << p.first + 1 << "\n";
                return 1;
            }
            uint32_t opcode = info.opcode & 0x3F;
            uint16_t imm16 = (uint16_t)(imm & 0xFFFF);
            word = (opcode << 26) | ((base & 0x1F) << 21) | ((rt & 0x1F) << 16) | imm16;
        }
        else if (!info.isR && mnemonic == "beq")
        {

            vector<string> args = split_commas(operands);
            if (args.size() != 3)
            {
                cerr << "beq expects 3 operands at line " << p.first + 1 << "\n";
                return 1;
            }
            int rs = regNumber(args[0]);
            int rt = regNumber(args[1]);
            string lab = trim(args[2]);
            if (rs < 0 || rt < 0)
            {
                cerr << "Invalid reg in beq at line " << p.first + 1 << "\n";
                return 1;
            }
            if (textLabels.find(lab) == textLabels.end())
            {
                cerr << "Unknown label '" << lab << "' in beq at line " << p.first + 1 << "\n";
                return 1;
            }
            int targetIndex = textLabels[lab];

            int offset = targetIndex - (instrIndex + 1);
            int16_t imm16 = (int16_t)offset;
            uint32_t opcode = info.opcode & 0x3F;
            word = (opcode << 26) | ((rs & 0x1F) << 21) | ((rt & 0x1F) << 16) | (uint16_t)imm16;
        }
        else if (!info.isR && mnemonic == "addi")
        {

            vector<string> args = split_commas(operands);
            if (args.size() != 3)
            {
                cerr << "addi expects 3 operands at line " << p.first + 1 << "\n";
                return 1;
            }
            int rt = regNumber(args[0]);
            int rs = regNumber(args[1]);
            long long imm;
            if (!parseInt(args[2], imm))
            {
                cerr << "Invalid immediate in addi at line " << p.first + 1 << "\n";
                return 1;
            }
            if (rt < 0 || rs < 0)
            {
                cerr << "Invalid register in addi at line " << p.first + 1 << "\n";
                return 1;
            }
            uint32_t opcode = info.opcode & 0x3F;
            uint16_t imm16 = (uint16_t)(imm & 0xFFFF);
            word = (opcode << 26) | ((rs & 0x1F) << 21) | ((rt & 0x1F) << 16) | imm16;
        }
        else
        {
            cerr << "Unhandled instruction case for '" << mnemonic << "' at line " << p.first + 1 << "\n";
            return 1;
        }

        cout << toBin(word, 32) << "    " << "# PC=" << (instrIndex * 4) << " instr#" << instrIndex << "\n";
        ++instrIndex;
    }

    return 0;
}
