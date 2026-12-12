/*
 * Showroom Billing Calculator (C)
 * Features: basic calculator, item-wise bill, discount, GST, invoice saved to bills.txt
 *
 * Compile:  gcc showroom_billing.c -o showroom_billing
 * Run:      ./showroom_billing        (Windows: showroom_billing.exe)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_ITEMS 50
#define BILL_FILE "bills.txt"

typedef struct {
    char name[50];
    double price;
    int qty;
} Item;

/* ---------- safe input helpers ---------- */

static void read_line(char *buf, int size) {
    if (fgets(buf, size, stdin)) {
        buf[strcspn(buf, "\n")] = '\0';
    } else {
        buf[0] = '\0';
    }
}

static double read_double(const char *prompt, double min, double max) {
    char buf[64], *end;
    double v;
    while (1) {
        printf("%s", prompt);
        read_line(buf, sizeof buf);
        v = strtod(buf, &end);
        if (end != buf && *end == '\0' && v >= min && v <= max) return v;
        printf("  Galat input, dobara likhein.\n");
    }
}

static int read_int(const char *prompt, int min, int max) {
    char buf[64], *end;
    long v;
    while (1) {
        printf("%s", prompt);
        read_line(buf, sizeof buf);
        v = strtol(buf, &end, 10);
        if (end != buf && *end == '\0' && v >= min && v <= max) return (int)v;
        printf("  Galat input, dobara likhein.\n");
    }
}

static int ask_yes(const char *prompt) {
    char buf[16];
    printf("%s", prompt);
    read_line(buf, sizeof buf);
    return (buf[0] == 'y' || buf[0] == 'Y');
}

/* ---------- 1. basic calculator ---------- */

static void calculator(void) {
    printf("\n--- CALCULATOR ---\n");
    printf("Operators: +  -  *  /  %%  (a %% b means a percent of b)\n");
    do {
        double a = read_double("First number : ", -1e12, 1e12);
        char op[16];
        printf("Operator     : ");
        read_line(op, sizeof op);
        double b = read_double("Second number: ", -1e12, 1e12);

        switch (op[0]) {
            case '+': printf("Result = %.2f\n", a + b); break;
            case '-': printf("Result = %.2f\n", a - b); break;
            case '*': printf("Result = %.2f\n", a * b); break;
            case '/':
                if (b == 0) printf("Error: zero se divide nahi ho sakta\n");
                else printf("Result = %.2f\n", a / b);
                break;
            case '%': printf("Result = %.2f\n", a * b / 100.0); break;
            default:  printf("Error: galat operator\n");
        }
    } while (ask_yes("Aur calculation? (y/n): "));
}

/* ---------- 2. billing ---------- */

static void print_invoice(FILE *out, const char *customer, const Item *items, int n,
                          double subtotal, double disc_pct, double disc_amt,
                          double gst_pct, double gst_amt, double total, long bill_no) {
    char when[32];
    time_t now = time(NULL);
    strftime(when, sizeof when, "%d-%m-%Y %H:%M", localtime(&now));

    fprintf(out, "\n==============================================\n");
    fprintf(out, "              SHOWROOM INVOICE\n");
    fprintf(out, "==============================================\n");
    fprintf(out, "Bill No : %ld\n", bill_no);
    fprintf(out, "Date    : %s\n", when);
    fprintf(out, "Customer: %s\n", customer);
    fprintf(out, "----------------------------------------------\n");
    fprintf(out, "%-3s %-18s %10s %4s %10s\n", "#", "Item", "Price", "Qty", "Amount");
    fprintf(out, "----------------------------------------------\n");
    for (int i = 0; i < n; i++) {
        fprintf(out, "%-3d %-18.18s %10.2f %4d %10.2f\n", i + 1, items[i].name,
                items[i].price, items[i].qty, items[i].price * items[i].qty);
    }
    fprintf(out, "----------------------------------------------\n");
    fprintf(out, "%-33s %10.2f\n", "Subtotal", subtotal);
    fprintf(out, "Discount (%.1f%%)%*s -%9.2f\n", disc_pct, 15, "", disc_amt);
    fprintf(out, "GST (%.1f%%)%*s %10.2f\n", gst_pct, 21, "", gst_amt);
    fprintf(out, "==============================================\n");
    fprintf(out, "%-33s %10.2f\n", "GRAND TOTAL (Rs)", total);
    fprintf(out, "==============================================\n");
    fprintf(out, "          Thank you! Visit again.\n\n");
}

static void new_bill(void) {
    Item items[MAX_ITEMS];
    int n = 0;
    char customer[60];

    printf("\n--- NEW BILL ---\n");
    printf("Customer name: ");
    read_line(customer, sizeof customer);
    if (customer[0] == '\0') strcpy(customer, "Walk-in Customer");

    do {
        if (n >= MAX_ITEMS) {
            printf("Maximum %d items ho gaye.\n", MAX_ITEMS);
            break;
        }
        printf("\nItem %d\n", n + 1);
        printf("  Name    : ");
        read_line(items[n].name, sizeof items[n].name);
        if (items[n].name[0] == '\0') strcpy(items[n].name, "Item");
        items[n].price = read_double("  Price   : ", 0.01, 1e9);
        items[n].qty = read_int("  Quantity: ", 1, 100000);
        n++;
    } while (ask_yes("Aur item add karein? (y/n): "));

    double subtotal = 0;
    for (int i = 0; i < n; i++) subtotal += items[i].price * items[i].qty;

    double disc_pct = read_double("\nDiscount % (0 agar nahi): ", 0, 100);
    double gst_pct = read_double("GST % (jaise 18)       : ", 0, 100);

    double disc_amt = subtotal * disc_pct / 100.0;
    double taxable = subtotal - disc_amt;
    double gst_amt = taxable * gst_pct / 100.0;
    double total = taxable + gst_amt;
    long bill_no = (long)(time(NULL) % 1000000);

    print_invoice(stdout, customer, items, n, subtotal, disc_pct, disc_amt,
                  gst_pct, gst_amt, total, bill_no);

    FILE *f = fopen(BILL_FILE, "a");
    if (f) {
        print_invoice(f, customer, items, n, subtotal, disc_pct, disc_amt,
                      gst_pct, gst_amt, total, bill_no);
        fclose(f);
        printf("Bill '%s' file mein save ho gaya.\n", BILL_FILE);
    } else {
        printf("Warning: bill file mein save nahi ho paya.\n");
    }
}

/* ---------- 3. view saved bills ---------- */

static void view_bills(void) {
    FILE *f = fopen(BILL_FILE, "r");
    char line[256];
    if (!f) {
        printf("\nAbhi tak koi bill save nahi hua.\n");
        return;
    }
    while (fgets(line, sizeof line, f)) fputs(line, stdout);
    fclose(f);
}

/* ---------- main menu ---------- */

int main(void) {
    int choice;
    do {
        printf("\n==============================\n");
        printf("   SHOWROOM BILLING SYSTEM\n");
        printf("==============================\n");
        printf("1. Calculator\n");
        printf("2. New Bill\n");
        printf("3. Saved Bills dekhein\n");
        printf("4. Exit\n");
        choice = read_int("Choice (1-4): ", 1, 4);

        switch (choice) {
            case 1: calculator(); break;
            case 2: new_bill(); break;
            case 3: view_bills(); break;
            case 4: printf("Dhanyawad!\n"); break;
        }
    } while (choice != 4);
    return 0;
}
