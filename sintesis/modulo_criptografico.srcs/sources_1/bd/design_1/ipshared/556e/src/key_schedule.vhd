library IEEE;
use IEEE.std_logic_1164.all;
use IEEE.numeric_std.all;

use work.des_pkg.all;

entity key_schedule is

    port (
        clk : in std_logic;
        rst : in std_logic;
        start : in std_logic;
        mode_i : in std_logic; -- Cifrar / descifrar
        key_i : in std_logic_vector(63 downto 0); -- clave de 64 bits con paridad       
        subkeys_o : out subkey_array; -- 16 subclaves de 48 bits
        sk_done_o : out std_logic -- Se activa cuando todas las subclaves estan disponibles
    );
end entity;

architecture key_schedule_arq of key_schedule is

    signal C_reg : std_logic_vector(27 downto 0);
    signal D_reg : std_logic_vector(27 downto 0);
    signal round_cnt : integer range 0 to 16 := 0;
    signal subkeys_reg : subkey_array;

    -- Señales de estado actual y proximo estado
    signal current_state, next_state : state_type;

    -- Funcion de permutacion inicial
    function pc1_permutation(key : std_logic_vector(63 downto 0)) return std_logic_vector is
        variable result : std_logic_vector(55 downto 0);
    begin
        for i in 0 to 55 loop
            result(55 - i) := key(64 - PC1(i));
        end loop;
        return result;
    end function;

    -- Funcion de rotacion de bits 
    function shift_left(input : std_logic_vector; n : integer) return std_logic_vector is
        variable result : std_logic_vector(input'range);
    begin
        result := input(input'high - n downto 0) & input(input'high downto input'high - n + 1);
        return result;
    end function;

    -- Funcion de permutacion final
    function permute_PC2(CD_in : std_logic_vector(55 downto 0)) return std_logic_vector is
        variable result : std_logic_vector(47 downto 0);
    begin
        for i in 0 to 47 loop
            result(47 - i) := CD_in(56 - PC2(i));
        end loop;
        return result;
    end function;
begin

    -- FSM - Registro de estado
    process (clk)
        variable key : std_logic_vector(55 downto 0);
        variable C_tmp : std_logic_vector(27 downto 0);
        variable D_tmp : std_logic_vector(27 downto 0);
        variable CD_tmp : std_logic_vector(55 downto 0);
        variable subkey_tmp : std_logic_vector(47 downto 0);
    begin
        if rising_edge(clk) then
            if rst = '1' then
                current_state <= IDLE;
                round_cnt <= 0;
                C_reg <= (others => '0');
                D_reg <= (others => '0');
                subkeys_reg <= (others => (others => '0'));
                subkeys_o <= (others => (others => '0'));
                sk_done_o <= '0';
            else
                current_state <= next_state;

                case current_state is
                    when IDLE =>
                        sk_done_o <= '0';
                        round_cnt <= 0;

                    when PC_1 =>
                        key := pc1_permutation(key_i);
                        C_reg <= key(55 downto 28);
                        D_reg <= key(27 downto 0);

                    when SHIFT =>

                        if (round_cnt = 0) or (round_cnt = 1) or (round_cnt = 8) or (round_cnt = 15) then
                            C_reg <= shift_left(C_reg, 1);
                            D_reg <= shift_left(D_reg, 1);
                        else
                            C_reg <= shift_left(C_reg, 2);
                            D_reg <= shift_left(D_reg, 2);
                        end if;

                    when PC_2 =>
                        CD_tmp := C_reg & D_reg;
                        -- Aplicar permutacion final
                        subkey_tmp := permute_PC2(CD_tmp);
                        subkeys_reg(round_cnt) <= subkey_tmp; -- Guardar subclave

                        if round_cnt < 15 then
                            round_cnt <= round_cnt + 1;
                        end if;

                    when DONE =>
                        if mode_i = '0' then -- '0' para cifrar dato - '1' descifrar dato
                            subkeys_o <= subkeys_reg;
                        else
                            for i in 0 to 15 loop
                                subkeys_o(i) <= subkeys_reg(15 - i);
                            end loop;
                        end if;
                        sk_done_o <= '1'; -- pone en alto la señal que indica que las subclaves se han generado
                    when others =>
                        null;
                end case;
            end if;
        end if;
    end process;

    -- FSM - Logica combinacional - genera proximo estado
    process (start, current_state, round_cnt)
    begin
        case current_state is
            when IDLE =>
                if start = '1' then
                    next_state <= PC_1;
                else
                    next_state <= IDLE;
                end if;
            when PC_1 =>
                next_state <= SHIFT;

            when SHIFT =>
                next_state <= PC_2;

            when PC_2 =>
                if round_cnt < 15 then
                    next_state <= SHIFT; -- Generar siguiente subclave
                else
                    next_state <= DONE; -- Fin de las 16 subclaves
                end if;

            when DONE =>
                next_state <= IDLE;

            when others =>
                next_state <= IDLE;
        end case;
    end process;

end architecture;