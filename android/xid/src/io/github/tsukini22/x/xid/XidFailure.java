/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 25/12/2026 by @author Tsukini

File Name:
##  @file XidFailure.java

File Description:
##  Why a pairing or a session failed, in the words shown to the user
\**************************************************************/

package io.github.tsukini22.x.xid;

import java.util.Locale;

public final class XidFailure extends Exception {
    public enum Why {
        NOT_CODE, NO_NATIVE, FORBIDDEN, WRONG_CODE, CLOSED, OTHER_COMPUTER,
        UNREACHABLE, NOT_PAIRED, REFUSED, NO_RIGHT, REVOKED, OTHER, PROTOCOL, RENEW
    }

    public final Why why;

    // Public: an application raises NO_RIGHT and the others with the words of the library
    public XidFailure(Why why) {
        super(text(why, Locale.getDefault().getLanguage().equals("fr")));
        this.why = why;
    }

    private static String text(Why why, boolean french) {
        switch (why) {
            case NOT_CODE: return french ? "Ce n'est pas un code d'appairage" : "This is not a code of a pairing";
            case NO_NATIVE: return french ? "Cette version ne peut pas appairer : sa partie native manque"
                : "This build cannot pair: its native part is missing";
            case FORBIDDEN:
                return french ? "Cet ordinateur a été révoqué sur ce téléphone" : "This computer was revoked on this phone";
            case WRONG_CODE: return french ? "Mauvais code" : "Wrong code";
            case CLOSED: return french ? "La fenêtre d'appairage de l'ordinateur est fermée" : "The pairing window of the computer is closed";
            case OTHER_COMPUTER: return french ? "Ce n'est pas l'ordinateur du QR code" : "This is not the computer of the QR code";
            case UNREACHABLE: return french ? "Ordinateur injoignable" : "The computer could not be reached";
            case NOT_PAIRED: return french ? "Cet ordinateur n'est pas appairé" : "This computer is not paired";
            case REFUSED: return french ? "Refusé par l'ordinateur" : "Refused by the computer";
            case NO_RIGHT:
                return french ? "Cet ordinateur ne donne à ce téléphone aucun droit dans cette application"
                    : "This computer gives this phone no right in this application";
            case REVOKED: return french ? "La clé de ce téléphone y est révoquée" : "The key of this phone is revoked there";
            case OTHER: return french ? "Un autre ordinateur ou une autre application répond là" : "Another computer or application answers there";
            case RENEW: return french ? "Redemander l'identité à xid" : "Ask xid for the identity again";
            default: return french ? "L'ordinateur ne parle pas cette version de xid" : "The computer does not speak this version of xid";
        }
    }
}
